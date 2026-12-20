import UIKit
import XCTest

@MainActor final class FreeTunnelUITests: XCTestCase {
    private var app = XCUIApplication()
    private let config = """
        [endpoint]
        name = "UI import"
        hostname = "vpn.example.org"
        addresses = ["192.0.2.1:443"]
        username = "fixture-user"
        password = "fixture-password"
        """
    override func setUpWithError() throws {
        continueAfterFailure = false
        XCUIDevice.shared.orientation = .portrait
        app.launchArguments = ["--ui-testing", "-AppleLanguages", "(en)", "-AppleLocale", "en_US"]
        app.launchEnvironment = ["FT_UI_TEST_RESET": "1", "FT_UI_TEST_CLIPBOARD": config]
    }
    private func tab(_ name: String) {
        app.buttons["tab-" + name].tap()
    }
    private func reveal(_ element: XCUIElement) {
        for _ in 0..<10 {
            if element.isHittable { return }
            let scroll = app.scrollViews.containing(.any, identifier: element.identifier).firstMatch
            if scroll.exists { scroll.swipeUp() } else { app.swipeUp() }
        }
        XCTAssertTrue(element.isHittable, "Cannot reach \(element.identifier)")
    }
    private func capture(_ name: String) {
        // Capture the display: application-frame cropping can clip landscape screenshots.
        let attachment = XCTAttachment(screenshot: XCUIScreen.main.screenshot())
        attachment.name = name
        attachment.lifetime = .keepAlways
        add(attachment)
    }
    private func relaunch() {
        app.terminate()
        app.launchEnvironment["FT_UI_TEST_RESET"] = "0"
        app.launch()
    }
    private func importConfig() {
        tab("servers")
        app.buttons["server-add"].tap()
        app.buttons["Paste from clipboard"].tap()
        app.buttons["confirm-action"].tap()
        XCTAssertTrue(app.buttons["server-edit-UI import"].waitForExistence(timeout: 5))
    }
    func testImportEditPersistAndDelete() {
        app.launch()
        importConfig()
        app.buttons["server-edit-UI import"].tap()
        let name = app.textFields["server-name"]
        XCTAssertTrue(name.waitForExistence(timeout: 5))
        name.tap()
        name.typeText(
            String(repeating: XCUIKeyboardKey.delete.rawValue, count: "UI import".count) + "Renamed"
        )
        capture("editor-keyboard")
        reveal(app.buttons["server-save"])
        app.buttons["server-save"].tap()
        XCTAssertTrue(app.buttons["server-edit-Renamed"].waitForExistence(timeout: 5))
        relaunch()
        tab("servers")
        app.buttons["server-edit-Renamed"].tap()
        XCTAssertEqual(app.textFields["server-host"].value as? String, "vpn.example.org")
        XCTAssertEqual(app.textFields["server-user"].value as? String, "fixture-user")
        app.buttons["Back"].tap()
        app.buttons["server-delete-Renamed"].tap()
        app.buttons["confirm-action"].tap()
        XCTAssertFalse(app.buttons["server-edit-Renamed"].exists)
        relaunch()
        tab("servers")
        XCTAssertFalse(app.buttons["server-edit-Renamed"].exists)
        capture("empty-servers-after-delete")
    }
    func testExportMenuOpensTheQRCode() {
        app.launch()
        importConfig()
        app.buttons["Export config"].firstMatch.tap()
        let show = app.buttons["export.qr"]
        XCTAssertTrue(show.waitForExistence(timeout: 5))
        show.tap()
        XCTAssertTrue(app.images["qr.code"].waitForExistence(timeout: 5))
        capture("export-qr")
        app.buttons["Back"].firstMatch.tap()
        XCTAssertFalse(app.images["qr.code"].exists)
    }
    func testInvalidImportDoesNotCreateServer() {
        app.launchEnvironment["FT_UI_TEST_CLIPBOARD"] = "tt://not-a-valid-config"
        app.launch()
        tab("servers")
        app.buttons["server-add"].tap()
        app.buttons["Paste from clipboard"].tap()
        XCTAssertTrue(app.staticTexts["notification"].waitForExistence(timeout: 5))
        XCTAssertEqual(
            app.buttons.matching(NSPredicate(format: "identifier BEGINSWITH 'server-edit-'")).count,
            0)
        capture("invalid-import")
        relaunch()
        tab("servers")
        XCTAssertEqual(
            app.buttons.matching(NSPredicate(format: "identifier BEGINSWITH 'server-edit-'")).count,
            0)
    }
    func testDuplicateImportOffersCopyAndReplacement() {
        app.launch()
        importConfig()
        app.buttons["server-add"].tap()
        app.buttons["Paste from clipboard"].tap()
        XCTAssertTrue(app.buttons["confirm-copy"].waitForExistence(timeout: 5))
        capture("import-replace-or-copy")
        app.buttons["confirm-action"].tap()
        XCTAssertEqual(app.buttons.matching(identifier: "server-edit-UI import").count, 1)
        app.buttons["server-add"].tap()
        app.buttons["Paste from clipboard"].tap()
        app.buttons["confirm-copy"].tap()
        XCTAssertEqual(app.buttons.matching(identifier: "server-edit-UI import").count, 2)
    }
    func testSubscriptionAsksBeforeFetching() {
        app.launchEnvironment["FT_UI_TEST_CLIPBOARD"] =
            "subscription_url = \"https://user:secret@example.invalid/sub\""
        app.launch()
        tab("servers")
        app.buttons["server-add"].tap()
        app.buttons["Paste from clipboard"].tap()
        XCTAssertTrue(app.buttons["confirm-action"].waitForExistence(timeout: 5))
        XCTAssertTrue(app.staticTexts["Fetch subscription from example.invalid?"].exists)
        capture("subscription-consent")
        app.buttons["Cancel"].tap()
        XCTAssertEqual(
            app.buttons.matching(NSPredicate(format: "identifier BEGINSWITH 'server-edit-'")).count,
            0)
    }
    func testManualRulesPersistAndRemove() {
        app.launch()
        tab("routing")
        let field = app.textFields["manual-rules"]
        field.tap()
        field.typeText("example.org, example.net\n")
        XCTAssertTrue(app.buttons["Remove example.org"].waitForExistence(timeout: 5))
        XCTAssertTrue(app.buttons["Remove example.net"].exists)
        capture("manual-rule-chips")
        relaunch()
        tab("routing")
        app.buttons["check-route"].tap()
        let domain = app.textFields["route-domain"]
        XCTAssertTrue(domain.waitForExistence(timeout: 5))
        domain.tap()
        domain.typeText("example.net")
        XCTAssertEqual(domain.value as? String, "example.net")
        domain.typeText("\n")
        let result = app.staticTexts["route-result"]
        XCTAssertTrue(result.waitForExistence(timeout: 5))
        XCTAssertEqual(result.label, "Bypass VPN")
        capture("domain-route")
        domain.coordinate(withNormalizedOffset: CGVector(dx: 0.9, dy: 0.5)).tap()
        domain.typeText(".org")
        XCTAssertFalse(result.exists)
        app.buttons["route-submit"].tap()
        XCTAssertTrue(result.waitForExistence(timeout: 5))
        XCTAssertEqual(result.label, "Through VPN")
        relaunch()
        tab("routing")
        app.buttons["Remove example.org"].tap()
        XCTAssertFalse(app.buttons["Remove example.org"].exists)
        XCTAssertTrue(app.buttons["Remove example.net"].exists)
        relaunch()
        tab("routing")
        XCTAssertFalse(app.buttons["Remove example.org"].exists)
        XCTAssertTrue(app.buttons["Remove example.net"].exists)
    }
    func testIPAddressRoute() {
        app.launch()
        tab("routing")
        let field = app.textFields["manual-rules"]
        field.tap()
        field.typeText("192.0.2.0/24\n")
        XCTAssertTrue(app.buttons["Remove 192.0.2.0/24"].waitForExistence(timeout: 5))
        relaunch()
        tab("routing")
        app.buttons["check-route"].tap()
        let input = app.textFields["route-domain"]
        XCTAssertTrue(input.waitForExistence(timeout: 5))
        input.tap()
        input.typeText("192.0.2.7")
        app.buttons["route-submit"].tap()
        let result = app.staticTexts["route-result"]
        XCTAssertTrue(result.waitForExistence(timeout: 5))
        XCTAssertEqual(result.label, "Bypass VPN")
        capture("ip-route")
    }

    func testNetworkNamesFromKeyboardAndSave() {
        app.launch()
        importConfig()
        tab("settings")
        let networks = app.buttons["network-rules"]
        reveal(networks)
        networks.tap()
        let enabled = app.switches["network-enabled"].firstMatch
        XCTAssertTrue(enabled.waitForExistence(timeout: 5))
        enabled.coordinate(withNormalizedOffset: CGVector(dx: 0.94, dy: 0.5)).tap()
        let name = app.textFields["network-name"].firstMatch
        XCTAssertTrue(name.waitForExistence(timeout: 5))
        reveal(name)
        name.tap()
        name.typeText("Home\n")
        XCTAssertTrue(app.buttons["Remove Home"].waitForExistence(timeout: 5))
        let mode = app.buttons["picker-network-mode"].firstMatch
        reveal(mode)
        mode.tap()
        app.buttons["picker-network-mode-option-Through VPN"].firstMatch.tap()
        XCTAssertFalse(app.buttons["Remove Home"].exists)
        reveal(name)
        name.tap()
        name.typeText("Studio")
        reveal(app.buttons["network-save"])
        app.buttons["network-save"].tap()
        expectation(for: NSPredicate(format: "exists == false"), evaluatedWith: name)
        waitForExpectations(timeout: 5)
        relaunch()
        tab("settings")
        reveal(networks)
        capture("network-mode")
        networks.tap()
        XCTAssertTrue(app.buttons["Remove Studio"].waitForExistence(timeout: 5))
        capture("networks-through")
        mode.tap()
        app.buttons["picker-network-mode-option-Bypass VPN"].firstMatch.tap()
        XCTAssertTrue(app.buttons["Remove Home"].waitForExistence(timeout: 5))
        capture("networks-bypass")
    }
    func testThemeAndIntervalPersist() {
        app.launch()
        tab("settings")
        XCTAssertEqual(app.buttons["picker-theme"].value as? String, "Dark")
        app.buttons["picker-theme"].tap()
        let currentTheme = app.buttons["picker-theme-option-Dark"]
        currentTheme.tap()
        expectation(for: NSPredicate(format: "exists == false"), evaluatedWith: currentTheme)
        waitForExpectations(timeout: 5)
        // Selecting the default again must dismiss the menu and leave navigation usable.
        tab("routing")
        XCTAssertTrue(app.textFields["manual-rules"].waitForExistence(timeout: 5))
        tab("settings")
        app.buttons["picker-theme"].tap()
        let lightTheme = app.buttons["picker-theme-option-Light"]
        lightTheme.tap()
        expectation(for: NSPredicate(format: "exists == false"), evaluatedWith: lightTheme)
        waitForExpectations(timeout: 5)
        XCTAssertEqual(app.buttons["picker-theme"].value as? String, "Light")
        tab("routing")
        reveal(app.buttons["picker-interval"])
        app.buttons["picker-interval"].tap()
        capture("interval-options")
        app.buttons["Every 2 hours"].tap()
        relaunch()
        tab("settings")
        XCTAssertEqual(app.buttons["picker-theme"].value as? String, "Light")
        tab("routing")
        reveal(app.buttons["picker-interval"])
        XCTAssertEqual(app.buttons["picker-interval"].value as? String, "Every 2 hours")
    }
    func testGeoListDirectionAndRemoval() {
        app.launch()
        tab("routing")
        reveal(app.buttons["picker-add-list"])
        app.buttons["picker-add-list"].tap()
        // The catalog is bundled; only the list download is a deterministic fixture.
        app.buttons["Blocked sites in Russia"].tap()
        let direction = app.buttons["picker-direction"]
        reveal(direction)
        direction.tap()
        app.buttons["Bypass VPN"].tap()
        relaunch()
        tab("routing")
        reveal(direction)
        XCTAssertEqual(direction.value as? String, "Bypass VPN")
        capture("geo-card")
        reveal(app.buttons["Remove"])
        app.buttons["Remove"].tap()
        XCTAssertFalse(direction.exists)
        relaunch()
        tab("routing")
        XCTAssertFalse(direction.exists)
    }
}

extension FreeTunnelUITests {
    func testPortraitAndLandscapeLayouts() {
        app.launchArguments = ["--ui-preview", "-AppleLanguages", "(ru)"]
        app.launchEnvironment = ["FT_PREVIEW_LONG_NAMES": "1", "FT_PREVIEW_SCENARIO": "connected"]
        app.launch()
        for orientation in [UIDeviceOrientation.portrait, .landscapeLeft] {
            XCUIDevice.shared.orientation = orientation
            let landscape = orientation == .landscapeLeft
            let rotated = NSPredicate { _, _ in
                let frame = self.app.windows.firstMatch.frame
                return landscape ? frame.width > frame.height : frame.height > frame.width
            }
            expectation(for: rotated, evaluatedWith: app.windows.firstMatch)
            waitForExpectations(timeout: 5)
            let label = orientation == .portrait ? "portrait" : "landscape"
            for page in ["connection", "servers", "routing", "settings", "logs"] {
                tab(page)
                XCTAssertTrue(app.buttons["tab-" + page].isHittable)
                capture(label + "-" + page)
            }
            tab("servers")
            app.buttons.matching(NSPredicate(format: "identifier BEGINSWITH 'server-edit-'"))
                .firstMatch.tap()
            XCTAssertTrue(app.textFields["server-name"].waitForExistence(timeout: 5))
            capture(label + "-editor")
            reveal(app.buttons["server-save"])
            let dialog = app.otherElements["app-dialog"].firstMatch
            XCTAssertTrue(dialog.exists)
            XCTAssertLessThanOrEqual(
                dialog.frame.maxY - app.buttons["server-save"].frame.maxY, 28,
                "The editor must end just below its action buttons, without an empty tablet-sized footer")
            capture(label + "-editor-bottom")
            app.buttons["server-save"].tap()
        }
    }
    func testLargeTextLayouts() {
        app.launchArguments = [
            "--ui-preview", "-AppleLanguages", "(ru)",
            "-UIPreferredContentSizeCategoryName", "UICTContentSizeCategoryAccessibilityL"
        ]
        app.launchEnvironment = ["FT_PREVIEW_LONG_NAMES": "1"]
        app.launch()
        for page in ["connection", "servers", "routing", "settings", "logs"] {
            tab(page)
            XCTAssertTrue(app.buttons["tab-" + page].isHittable)
            capture("large-text-" + page)
        }
        tab("routing")
        reveal(app.buttons["picker-interval"])
        app.buttons["picker-interval"].tap()
        capture("large-text-interval")
        XCTAssertTrue(app.buttons["Никогда"].exists)
    }
}
