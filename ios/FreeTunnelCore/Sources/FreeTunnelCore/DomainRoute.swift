import Foundation

public struct DomainRoute: Equatable {
    public enum Reason: Equatable {
        case manual(String), list(String), fallback, standard, disabled
    }
    public let direction: Direction
    public let reason: Reason
    private static func domainKeys(_ input: String) throws -> Set<String> {
        var raw = input.trimmingCharacters(in: .whitespacesAndNewlines)
        if raw.hasSuffix(".") { raw.removeLast() }
        guard !raw.contains("*"), let host = GeoParser.domain(raw), host.contains("."),
            GeoParser.ip(host) == nil, host.split(separator: ".").last?.allSatisfy(\.isNumber) == false
        else { throw ClientError.invalidList }
        let plain = host.hasPrefix("www.") ? String(host.dropFirst(4)) : host
        var result: Set<String> = [plain, "www." + plain]
        if plain != host { result.insert("*." + plain) }
        for index in plain.indices where plain[index] == "." {
            result.insert("*" + String(plain[index...]))
        }
        return result
    }
    public static func preview(
        _ input: String, routing: Routing, snapshots: [String: GeoSnapshot]
    ) throws -> DomainRoute {
        let raw = input.trimmingCharacters(in: .whitespacesAndNewlines)
        guard !raw.contains("/"), !raw.contains("%"), !raw.contains("\0") else { throw ClientError.invalidList }
        let address = try? IPRoutes.parse(raw)
        let keys = address == nil ? try domainKeys(raw) : Set<String>()
        func matches(_ entry: String) -> Bool {
            guard let address else { return keys.contains(entry) }
            guard entry.contains(":") == address.ipv6, let range = try? IPRoutes.parse(entry) else { return false }
            return range.contains(address)
        }
        guard routing.enabled else { return DomainRoute(direction: .vpn, reason: .disabled) }
        var best: (tier: Int, result: DomainRoute)?
        let count = try routing.visitRules(snapshots: snapshots) { tier, entries, list in
            guard tier < (best?.tier ?? 4), let entry = entries.first(where: matches) else { return }
            let reason = list.map { Reason.list(address == nil ? $0 : $0 + "\n" + entry) } ?? .manual(entry)
            best = (tier, DomainRoute(direction: tier.isMultiple(of: 2) ? .vpn : .bypass, reason: reason))
        }
        if let best { return best.result }
        if count == 0 && routing.defaultDirection == .bypass {
            return DomainRoute(direction: .vpn, reason: .fallback)
        }
        return DomainRoute(direction: routing.defaultDirection, reason: .standard)
    }
}

extension Routing {
    // Share validation, list availability and precedence with the tunnel configuration.
    @discardableResult
    func visitRules(
        snapshots: [String: GeoSnapshot], initialCount: Int = 0,
        visit: (Int, [String], String?) -> Void
    ) throws -> Int {
        var count = initialCount
        for (text, tier) in [(manualVPN, 0), (manualBypass, 1)] {
            let entries = try text.split(whereSeparator: { $0.isNewline }).compactMap { line -> String? in
                let raw = line.trimmingCharacters(in: .whitespaces)
                if raw.isEmpty { return nil }
                guard let entry = GeoParser.manual(raw) else { throw ClientError.invalidList }
                return entry
            }
            count += entries.count
            visit(tier, entries, nil)
        }
        for list in lists where list.enabled {
            guard let snapshot = snapshots[list.id], snapshot.source == list.source, snapshot.kind == list.kind else {
                // A missing bypass list leaves traffic in VPN. A missing VPN list blocks connection.
                if list.direction == .bypass { continue }
                throw ClientError.emptyList
            }
            count += snapshot.entries.count
            visit(list.direction == .vpn ? 2 : 3, snapshot.entries, list.name)
        }
        guard count <= 100_000 else { throw ClientError.tooLarge }
        return count
    }
}
