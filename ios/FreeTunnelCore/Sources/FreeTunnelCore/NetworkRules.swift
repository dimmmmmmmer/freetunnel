import Foundation

/// Rules are evaluated in order. iOS has no dedicated Ethernet match.
public struct NetworkRules: Codable, Equatable, Sendable {
    public struct Selection: Codable, Equatable, Sendable {
        public var wifi = false
        public var cellular = false
        public var other = false
        public var names: [String] = []
    }
    public var enabled = false
    public var through = false
    public var included = Selection()
    public var excluded = Selection()
    public var selected: Selection {
        get { through ? included : excluded }
        set {
            if through { included = newValue } else { excluded = newValue }
        }
    }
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
        if !selected.names.contains(name) { selected.names.append(name) }
        return true
    }

    public var plan: [Rule] {
        guard enabled else { return [] }
        var rules: [Rule] = []
        let names = selected.names.filter(Self.valid)
        if !selected.wifi && !names.isEmpty { rules.append(Rule(.wifi, through, names: names)) }
        rules.append(Rule(.wifi, through == selected.wifi))
        rules.append(Rule(.cellular, through == selected.cellular))
        rules.append(Rule(.any, through == selected.other))
        return rules
    }
}
