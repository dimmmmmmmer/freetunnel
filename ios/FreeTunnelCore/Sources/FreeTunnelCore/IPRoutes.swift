import Foundation

#if canImport(Darwin)
    import Darwin
#else
    import Glibc
#endif

public struct IPRoute: Equatable {
    public let address: String
    public let prefix: Int
    public let ipv6: Bool
    fileprivate let bytes: [UInt8]

    func contains(_ target: IPRoute) -> Bool {
        guard ipv6 == target.ipv6 else { return false }
        let whole = prefix / 8
        guard bytes.prefix(whole) == target.bytes.prefix(whole) else { return false }
        let remainder = prefix % 8
        if remainder == 0 { return true }
        return (bytes[whole] ^ target.bytes[whole]) >> (8 - remainder) == 0
    }

    public var ipv4Mask: String {
        let mask: UInt32 = prefix == 0 ? 0 : UInt32.max << (32 - prefix)
        return [24, 16, 8, 0].map { String((mask >> $0) & 255) }.joined(separator: ".")
    }
}
public enum IPRoutes {
    public static func parse(_ value: String) throws -> IPRoute {
        let parts = value.split(separator: "/", omittingEmptySubsequences: false)
        guard (1...2).contains(parts.count) else { throw ClientError.invalidList }
        let address = String(parts[0])
        let ipv6 = address.contains(":")
        var bytes = [UInt8](repeating: 0, count: ipv6 ? 16 : 4)
        guard !address.contains("\0"), inet_pton(ipv6 ? AF_INET6 : AF_INET, address, &bytes) == 1
        else { throw ClientError.invalidList }
        let maxBits = ipv6 ? 128 : 32
        let prefix = parts.count == 1 ? maxBits : Int(parts[1]) ?? -1
        guard (0...maxBits).contains(prefix) else { throw ClientError.invalidList }
        return IPRoute(address: address, prefix: prefix, ipv6: ipv6, bytes: bytes)
    }
    public static func isValid(_ value: String) -> Bool { (try? parse(value)) != nil }
}
