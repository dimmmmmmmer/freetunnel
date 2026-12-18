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
        settings.networks.wifi = true
        settings.networks.other = true
        XCTAssertTrue(settings.networks.add("Studio: 5G"))
        XCTAssertTrue(settings.networks.add("Studio: 5G"))
        let data = try JSONEncoder().encode(settings)
        let rules = try JSONDecoder().decode(Preferences.self, from: data).networks.plan
        XCTAssertEqual(rules.map(\.link), [.wifi, .wifi, .cellular, .any])
        XCTAssertEqual(rules.map(\.connect), [false, true, false, true])
        XCTAssertEqual(rules.map(\.names), [["Studio: 5G"], [], [], []])
    }

    func testEmptyNamesDoNotMatchAllWifi() {
        var rules = NetworkRules()
        rules.wifi = true
        XCTAssertFalse(rules.add(" "))
        XCTAssertFalse(rules.add(String(repeating: "я", count: 17)))
        XCTAssertEqual(rules.plan.first?.connect, true)
        XCTAssertTrue(rules.add(String(repeating: "я", count: 16)))
        rules.wifi = false
        XCTAssertTrue(rules.plan.isEmpty)
        rules.cellular = true
        XCTAssertEqual(rules.plan.map(\.connect), [false, true, false])
    }
}
