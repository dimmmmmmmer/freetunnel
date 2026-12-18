import Foundation

/// Rules are evaluated in order. iOS has no dedicated Ethernet match.
public struct NetworkRules: Codable, Equatable, Sendable {
    public var wifi = false
    public var cellular = false
    public var other = false
    public var trusted: [String] = []
    public var enabled: Bool { wifi || cellular || other }
    public init() {}

    public enum Link: Equatable, Sendable { case wifi, cellular, any }
    public struct Rule: Equatable, Sendable {
        public let link: Link
        public let connect: Bool
        public let names: [String]
        init(_ link: Link, _ connect: Bool, names: [String] = []) {
            self.link = link
            self.connect = connect
            self.names = names
        }
    }

    public static func valid(_ name: String) -> Bool {
        !name.trimmingCharacters(in: .whitespacesAndNewlines).isEmpty &&
            name.utf8.count <= 32 && !name.unicodeScalars.contains { $0.properties.generalCategory == .control }
    }

    public mutating func add(_ name: String) -> Bool {
        guard Self.valid(name) else { return false }
        if !trusted.contains(name) { trusted.append(name) }
        return true
    }

    public var plan: [Rule] {
        guard enabled else { return [] }
        var rules: [Rule] = []
        let names = trusted.filter(Self.valid)
        if wifi && !names.isEmpty { rules.append(Rule(.wifi, false, names: names)) }
        rules.append(Rule(.wifi, wifi))
        rules.append(Rule(.cellular, cellular))
        rules.append(Rule(.any, other))
        return rules
    }
}
