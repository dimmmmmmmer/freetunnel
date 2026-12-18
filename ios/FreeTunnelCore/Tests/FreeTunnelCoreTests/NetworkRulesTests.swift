import XCTest
@testable import FreeTunnelCore

final class NetworkRulesTests: XCTestCase {
    func testUpgradeDoesNotInstallRules() throws {
        let old = try JSONDecoder().decode(Preferences.self, from: Data(#"{"autoConnect":true}"#.utf8))
        XCTAssertTrue(old.autoConnect)
        XCTAssertTrue(old.networks.plan.isEmpty)
    }

    func testTrustedWifiBeforeTransportAndCatchAllLast() throws {
        var settings = Preferences()
        settings.networks.enabled = true
        settings.networks.selected.cellular = true
        settings.networks.through = true
        XCTAssertTrue(settings.networks.add("Cafe"))
        settings.networks.through = false
        XCTAssertTrue(settings.networks.add("Studio: 5G"))
        XCTAssertTrue(settings.networks.add("Studio: 5G"))
        let data = try JSONEncoder().encode(settings)
        var restored = try JSONDecoder().decode(Preferences.self, from: data).networks
        let rules = restored.plan
        XCTAssertEqual(rules.map(\.link), [.wifi, .wifi, .cellular, .any])
        XCTAssertEqual(rules.map(\.connect), [false, true, false, true])
        XCTAssertEqual(rules.map(\.names), [["Studio: 5G"], [], [], []])
        restored.through = true
        XCTAssertEqual(restored.plan.map(\.names), [["Cafe"], [], [], []])
        XCTAssertEqual(restored.plan.map(\.connect), [true, false, false, false])
        restored.selected.wifi = true
        XCTAssertEqual(restored.plan.map(\.connect), [true, false, false])
        restored.through = false
        XCTAssertEqual(restored.plan, rules)
    }

    func testEmptyNamesDoNotMatchAllWifi() {
        var rules = NetworkRules()
        rules.enabled = true
        XCTAssertFalse(rules.add(" "))
        XCTAssertFalse(rules.add(String(repeating: "я", count: 17)))
        XCTAssertEqual(rules.plan.first?.connect, true)
        XCTAssertTrue(rules.add(String(repeating: "я", count: 16)))
        rules.enabled = false
        XCTAssertTrue(rules.plan.isEmpty)
        rules.enabled = true
        rules.selected.wifi = true
        XCTAssertEqual(rules.plan.map(\.connect), [false, true, true])
    }
}
