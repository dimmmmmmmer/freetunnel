import Foundation
import FreeTunnelCore

// Run from the directory containing the two default .dat files. See README.md.
func measure<T>(_ name: String, _ operation: () throws -> T) rethrows -> T {
    var result = try operation()
    var samples = [Double]()
    for _ in 0..<7 {
        let start = DispatchTime.now().uptimeNanoseconds
        let value = try operation()
        samples.append(Double(DispatchTime.now().uptimeNanoseconds - start) / 1e6)
        result = value
    }
    print(name, String(format: "%.3f ms", samples.sorted()[3]))
    return result
}

var routing = Routing()
routing.lists = GeoList.freshInstallDefaults()
var snapshots = [String: GeoSnapshot]()
for list in routing.lists {
    let name = try GeoParser.source(list.source).url.lastPathComponent
    let data = try Data(contentsOf: URL(fileURLWithPath: name))
    let snapshot = try measure(name) { try GeoParser.parse(data, list: list) }
    print(snapshot.entries.count, "rules,", snapshot.skipped, "skipped")
    snapshots[list.id] = snapshot
    let bytes = try JSONEncoder().encode(snapshot)
    let cached = try measure("Read \(name) JSON") { try JSONDecoder().decode(GeoSnapshot.self, from: bytes) }
    precondition(cached.entries == snapshot.entries)
}
let text = """
[endpoint]
hostname = "vpn.example.org"
addresses = ["192.0.2.1:443"]
username = "demo"
password = "demo"
"""
let config = try Configuration(text)
let tunnel = try measure("Prepare tunnel") {
    try config.tunnel(routing: routing, snapshots: snapshots, killSwitch: true)
}
let parsed = try measure("Read tunnel") { try Configuration(tunnel, maximumBytes: 8_388_608) }
precondition(parsed.hostname == config.hostname)
print(tunnel.utf8.count, "configuration bytes")
if let path = CommandLine.arguments.dropFirst().first {
    try Data(tunnel.utf8).write(to: URL(fileURLWithPath: path))
}
let message = "26.06.2026 19:57:38.006946 INFO example.org connected"
let lines = measure("Format 1000 core events") {
    (0..<1000).map { _ in LogLines.entry(message, isCore: true) }
}
let log = lines.joined(separator: "\n")
let shown = measure("Show last 1000 lines") { LogLines.shownText(log) }
precondition(shown.split(separator: "\n").count == 1000)
