import Foundation

#if canImport(Darwin)
    import Darwin
#else
    import Glibc
#endif

public enum GeoParser {
    public static let maximumBytes = 32 * 1024 * 1024
    public static let maximumEntries = 100_000
    public static func source(_ text: String) throws -> (url: URL, category: String?) {
        guard var parts = URLComponents(string: text), parts.scheme == "https",
            parts.host?.isEmpty == false, parts.user == nil, parts.password == nil
        else {
            throw ClientError.invalidSource
        }
        let category = parts.fragment
        if let category, category.isEmpty || category.contains("@") { throw ClientError.invalidSource }
        if parts.path.lowercased().hasSuffix(".dat") && category == nil { throw ClientError.invalidSource }
        parts.fragment = nil
        guard let url = parts.url else { throw ClientError.invalidSource }
        return (url, category)
    }
    public static func manual(_ text: String) -> String? {
        ip(text) ?? domain(text)
    }
    public static func domain(_ raw: String) -> String? {
        var text = raw.lowercased().trimmingCharacters(in: .whitespacesAndNewlines)
        var prefix = ""
        if text.hasPrefix("*.") {
            prefix = "*."
            text.removeFirst(2)
        }
        guard !text.isEmpty, text.utf8.count <= 253, !text.contains(":"), !text.contains("/"),
            !text.contains("@"), !text.contains(" "), !text.contains("?"), !text.contains("#")
        else { return nil }
        guard let host = URL(string: "https://" + text)?.host, !host.isEmpty else { return nil }
        let labels = host.split(separator: ".", omittingEmptySubsequences: false)
        guard host.utf8.count <= 253, labels.allSatisfy(isDomainLabel) else { return nil }
        return prefix + host
    }
    private static func isDomainLabel(_ label: Substring) -> Bool {
        !label.isEmpty && label.count <= 63 && label.first != "-" && label.last != "-"
            && label.utf8.allSatisfy { (97...122).contains($0) || (48...57).contains($0) || $0 == 45 }
    }
    public static func ip(_ raw: String) -> String? {
        let parts = raw.split(separator: "/", omittingEmptySubsequences: false)
        guard parts.count <= 2, let address = parts.first else { return nil }
        let text = String(address)
        var bytes = [UInt8](repeating: 0, count: 16)
        let family: Int32 = text.contains(":") ? AF_INET6 : AF_INET
        guard inet_pton(family, text, &bytes) == 1 else { return nil }
        if parts.count == 2 {
            guard let length = Int(parts[1]), length >= 0, length <= (family == AF_INET ? 32 : 128) else {
                return nil
            }
            return text.lowercased() + "/" + String(length)
        }
        return text.lowercased()
    }
    public static func parse(_ data: Data, list: GeoList) throws -> GeoSnapshot {
        guard data.count <= maximumBytes else { throw ClientError.tooLarge }
        let parsedSource = try source(list.source)
        var parser = ListParser(kind: list.kind)
        if let category = parsedSource.category {
            try parser.readDatabase(data, category: category)
        } else {
            try parser.readText(data)
        }
        guard !parser.entries.isEmpty else { throw ClientError.emptyList }
        return GeoSnapshot(
            source: list.source, kind: list.kind,
            entries: parser.entries.sorted(), skipped: parser.skipped
        )
    }
}

private struct ListParser {
    let kind: ListKind
    var entries = Set<String>()
    var skipped = 0

    mutating func add(_ entry: String?) throws {
        if let entry { entries.insert(entry) } else { skipped += 1 }
        if entries.count > GeoParser.maximumEntries { throw ClientError.tooLarge }
    }

    mutating func readDatabase(_ data: Data, category: String) throws {
        var root = ProtoReader(data)
        let requested = category.lowercased()
        var found = false
        while let field = try root.next() {
            guard field.number == 1, let range = field.range else { continue }
            let record = data[range]
            // The final code and inversion flag can come after the members. Check
            // framing in every category, then visit members only in matches.
            let metadata = try DatabaseRecord(record)
            guard metadata.code.lowercased() == requested else { continue }
            guard kind != .ips || !metadata.inverted else { throw ClientError.unsupportedFormat }
            found = true
            var reader = ProtoReader(record)
            while let member = try reader.next() {
                if member.number == 2, let bytes = member.range { try readMember(data[bytes]) }
            }
        }
        guard found else { throw ClientError.emptyList }
    }

    mutating func readMember(_ data: Data) throws {
        var reader = ProtoReader(data)
        var type: UInt64 = 0
        var bytes = Data()
        let typeField = kind == .sites ? 1 : 2
        let dataField = kind == .sites ? 2 : 1
        while let part = try reader.next() {
            if part.number == typeField { type = part.integer ?? 0 }
            if part.number == dataField { bytes = part.range.map { data[$0] } ?? Data() }
        }
        if kind == .sites {
            try readDomain(bytes, type: type)
        } else {
            try add(Self.cidr(bytes, prefix: type))
        }
    }

    mutating func readDomain(_ bytes: Data, type: UInt64) throws {
        guard let text = String(data: bytes, encoding: .utf8), let host = GeoParser.domain(text) else {
            skipped += 1
            return
        }
        switch type {
        case 2:
            try add(host)
            try add("*." + host)
        case 3: try add(host)
        default: skipped += 1  // Substrings and regular expressions are not domain rules.
        }
    }

    static func cidr(_ bytes: Data, prefix: UInt64) throws -> String {
        guard bytes.count == 4 || bytes.count == 16, prefix <= UInt64(bytes.count * 8) else {
            throw ClientError.invalidList
        }
        var output = [CChar](repeating: 0, count: Int(INET6_ADDRSTRLEN))
        let family = bytes.count == 4 ? AF_INET : AF_INET6
        let size = socklen_t(output.count)
        let converted = bytes.withUnsafeBytes { pointer in
            inet_ntop(family, pointer.baseAddress, &output, size)
        }
        guard converted != nil else { throw ClientError.invalidList }
        return String(cString: output) + "/" + String(prefix)
    }

    mutating func readText(_ data: Data) throws {
        guard let text = String(data: data, encoding: .utf8), !text.contains("\0") else {
            throw ClientError.invalidList
        }
        for line in text.split(whereSeparator: { $0.isNewline }) {
            let value = line.trimmingCharacters(in: .whitespaces)
            if value.isEmpty || value.hasPrefix("#") || value.hasPrefix("!") { continue }
            try readLine(value)
        }
    }

    mutating func readLine(_ value: String) throws {
        if kind == .ips {
            try add(GeoParser.ip(value))
        } else if value.hasPrefix("full:") {
            try add(GeoParser.domain(String(value.dropFirst(5))))
        } else {
            let plain = value.hasPrefix("domain:") ? String(value.dropFirst(7)) : value
            guard let host = GeoParser.domain(plain) else {
                skipped += 1
                return
            }
            try add(host)
            if !host.hasPrefix("*.") { try add("*." + host) }
        }
    }
}

private struct DatabaseRecord {
    var code = ""
    var inverted = false

    init(_ data: Data) throws {
        var reader = ProtoReader(data)
        while let field = try reader.next() {
            switch field.number {
            case 1: code = field.range.flatMap { String(data: data[$0], encoding: .utf8) } ?? ""
            case 3: inverted = (field.integer ?? 0) != 0
            default: break
            }
        }
    }
}

private struct ProtoReader {
    struct Field {
        var number: Int
        var integer: UInt64?
        var range: Range<Int>?
    }
    let data: Data
    var offset: Int
    init(_ data: Data) {
        self.data = data
        offset = data.startIndex  // Slices keep the original file's indices.
    }
    mutating func varint() throws -> UInt64 {
        var result: UInt64 = 0
        for shift in stride(from: 0, through: 63, by: 7) {
            guard offset < data.endIndex else { throw ClientError.invalidList }
            let byte = data[offset]
            offset += 1
            if shift == 63 && byte > 1 { throw ClientError.invalidList }
            result |= UInt64(byte & 127) << shift
            if byte & 128 == 0 { return result }
        }
        throw ClientError.invalidList
    }
    mutating func next() throws -> Field? {
        if offset == data.endIndex { return nil }
        let tag = try varint()
        guard tag >> 3 > 0 else { throw ClientError.invalidList }
        var field = Field(number: Int(tag >> 3))
        switch tag & 7 {
        case 0: field.integer = try varint()
        case 2:
            let length = try varint()
            guard length <= UInt64(data.endIndex - offset) else { throw ClientError.invalidList }
            field.range = offset..<(offset + Int(length))
            offset += Int(length)
        case 1, 5:
            let length = tag & 7 == 1 ? 8 : 4
            guard length <= data.endIndex - offset else { throw ClientError.invalidList }
            offset += length
        default: throw ClientError.invalidList
        }
        return field
    }
}
