import BackgroundTasks
import Foundation
import FreeTunnelCore
import SwiftUI
import VpnClientFramework

@MainActor final class AppState: ObservableObject {
    @Published var preferences = Preferences() { didSet { persist() } }
    @Published var snapshots: [String: GeoSnapshot] = [:]
    @Published var busy = Set<String>()
    @Published var message: String?
    @Published var openDialogs = Set<UUID>()
    @Published var loaded = false
    @Published var importText = ""
    @Published var dialog: AppDialogRoute?
    @Published var confirmation: AppConfirmation? {
        didSet {
            if confirmation == nil { Task { @MainActor in self.nextImport() } }
        }
    }
    @Published var openAddMenu = false
    @Published var pings: [UUID: String] = [:]
    @Published var pinging = false
    @Published var geoErrors: [String: String] = [:]
    @Published var updateStatus = "Check for updates"
    @Published var updateURL: URL?
    @Published var checkingUpdate = false
    var pendingImports: [ImportDocument.Document] = []
    var importing = false
    var reconnectTask: Task<Void, Never>?
    let vpn = VPNController()
    var isPreview: Bool {
        #if DEBUG
            return ProcessInfo.processInfo.arguments.contains("--ui-preview")
        #else
            return false
        #endif
    }
    private let encoder = JSONEncoder()
    private let decoder = JSONDecoder()
    var selected: Profile? { preferences.profiles.first { $0.id == preferences.selectedID } }
    init() {
        prepareUITests()
        #if DEBUG
            if isPreview {
                loadPreviewState()
                return
            }
        #endif
        var seededLists: [GeoList] = []
        do {
            let path = try Identity.directory().appendingPathComponent("preferences.json")
            if FileManager.default.fileExists(atPath: path.path) {
                preferences = try decoder.decode(Preferences.self, from: Data(contentsOf: path))
            } else if !UITestSupport.enabled {
                // Nothing was ever saved: start with the desktop's default geo lists. Saved
                // preferences, even with empty lists, are never touched.
                preferences = Preferences.freshInstall()
                seededLists = preferences.splitProfiles[0].routing.lists
            }
            for profile in preferences.splitProfiles {
                for list in profile.routing.lists {
                    if let data = try? Data(contentsOf: cachePath(list.id)),
                        let snapshot = try? decoder.decode(GeoSnapshot.self, from: data),
                        snapshot.source == list.source, snapshot.kind == list.kind {
                        snapshots[list.id] = snapshot
                    }
                }
            }
            loaded = true
            if !seededLists.isEmpty {
                persist()
                Task { for list in seededLists { await refresh(list) } }
            }
        } catch { message = ClientError.storageFailed.rawValue }
    }
    #if DEBUG
        private func loadPreviewState() {
            var profile = Profile(
                name: ProcessInfo.processInfo.environment["FT_PREVIEW_LONG_NAMES"] == "1"
                    ? "Очень длинное название сервера — Германия, Франкфурт-на-Майне, основной сервер"
                    : "FreeTunnel demo")
            profile.routing.defaultDirection = .bypass
            profile.routing.manualVPN = "example.org"
            let list = GeoList(
                name: "Blocked sites in Russia", source: "https://example.com/sites.txt",
                kind: .sites, direction: .vpn)
            profile.routing.lists = [list]
            preferences.splitProfiles = [
                SplitProfile(name: "Default", routing: profile.routing)
            ]
            preferences.profiles = [profile]
            preferences.selectedID = profile.id
            snapshots[list.id] = GeoSnapshot(
                source: list.source, kind: list.kind,
                entries: [
                    "example.org",
                    "*.example.org"
                ], skipped: 0)
            let scenario = ProcessInfo.processInfo.environment["FT_PREVIEW_SCENARIO"] ?? ""
            if scenario == "network-off" {
                preferences.networks.enabled = true
                preferences.networks.excluded.names = ["Home"]
            }
            vpn.preparePreview(scenario)
            if scenario == "connected" { pings[profile.id] = "38 ms" }
            loaded = true
        }
    #endif
    func report(_ error: Error) {
        // URL errors often include subscription credentials. Never display raw errors.
        message = (error as? ClientError ?? .networkFailed).rawValue
    }
    private func prepareUITests() {
        #if DEBUG && targetEnvironment(simulator)
            if UITestSupport.enabled {
                if ProcessInfo.processInfo.environment["FT_UI_TEST_RESET"] == "1",
                    let directory = try? UITestSupport.directory() {
                    try? FileManager.default.removeItem(at: directory)
                }
                if let clipboard = ProcessInfo.processInfo.environment["FT_UI_TEST_CLIPBOARD"] {
                    UIPasteboard.general.string = clipboard
                }
            }
        #endif
    }
    private func persist() {
        guard loaded, !isPreview else { return }
        do {
            let data = try encoder.encode(preferences)
            try data.write(
                to: Identity.directory().appendingPathComponent("preferences.json"),
                options: [.atomic, .completeFileProtectionUntilFirstUserAuthentication])
            scheduleRefresh()
        } catch { message = ClientError.storageFailed.rawValue }
    }
    func cachePath(_ id: String) throws -> URL {
        guard UUID(uuidString: id) != nil else { throw ClientError.invalidList }
        let directory = try Identity.directory().appendingPathComponent("geo", isDirectory: true)
        try FileManager.default.createDirectory(at: directory, withIntermediateDirectories: true)
        return directory.appendingPathComponent(id + ".json")
    }
    func secret(_ profile: Profile) throws -> Secret {
        if isPreview { return Secret(toml: Self.previewConfig) }
        return try decoder.decode(Secret.self, from: Vault.read(profile.id.uuidString))
    }
    func update(_ profile: Profile) {
        guard let index = preferences.profiles.firstIndex(where: { $0.id == profile.id }) else {
            return
        }
        preferences.profiles[index] = profile
    }
}

extension AppState {
    func add(toml: String, subscription: String? = nil, splitProfile: String? = nil) throws {
        guard loaded else { throw ClientError.storageFailed }
        let config = try Configuration(toml)
        var profile = Profile(name: config.name)
        profile.routing = config.importedRouting
        profile.subscriptionEnabled = subscription != nil
        profile.subscriptionUpdated = subscription == nil ? nil : Date()
        let record = Secret(
            toml: try config.storingImportedRulesInProfile(), subscription: subscription)
        try Vault.write(encoder.encode(record), key: profile.id.uuidString)
        if let splitProfile {
            profile.splitProfile = splitProfile
        } else {
            assignImportedRouting(&profile)
        }
        preferences.profiles.append(profile)
        if preferences.selectedID == nil { preferences.selectedID = profile.id }
    }
    func importFiles(_ urls: [URL]) {
        guard urls.count <= 100 else {
            report(ClientError.tooLarge)
            return
        }
        var batch: [ImportDocument.Document] = []
        for url in urls {
            do {
                let access = url.startAccessingSecurityScopedResource()
                defer { if access { url.stopAccessingSecurityScopedResource() } }
                let size = try url.resourceValues(forKeys: [.fileSizeKey]).fileSize ?? 0
                guard size <= Configuration.maximumBytes else { throw ClientError.tooLarge }
                let data = try Data(contentsOf: url)
                guard let text = String(data: data, encoding: .utf8) else {
                    throw ClientError.invalidConfig
                }
                for item in try ImportDocument.split(text) {
                    guard batch.count < 100 else { throw ClientError.tooLarge }
                    do { batch.append(try ImportDocument.parse(item)) } catch { report(error) }
                }
            } catch { report(error) }
            if batch.count >= 100 { break }
        }
        enqueueImports(batch)
    }
    func remove(_ profile: Profile) async throws {
        // An unrelated saved server is editable while the selected VPN runs.
        guard vpn.isDisconnected || selected?.id != profile.id else {
            throw ClientError.tunnelFailed
        }
        if selected?.id == profile.id && preferences.networks.enabled {
            try await saveNetworks(NetworkRules())
        }
        try Vault.remove(profile.id.uuidString)
        preferences.profiles.removeAll { $0.id == profile.id }
        if preferences.selectedID == profile.id {
            preferences.selectedID = preferences.profiles.first?.id
        }

    }
    func refresh(_ list: GeoList) async {
        guard busy.insert(list.id).inserted else { return }
        defer { busy.remove(list.id) }
        do {
            let url = try GeoParser.source(list.source).url
            let data: Data
            if UITestSupport.enabled {
                data = Data("example.org\nexample.net\n".utf8)
            } else {
                data = try await Downloads.read(URLRequest(url: url), limit: GeoParser.maximumBytes)
            }
            let snapshot = try await Task.detached { try GeoParser.parse(data, list: list) }.value
            guard
                preferences.splitProfiles.contains(where: { profile in
                    profile.routing.lists.contains {
                        $0.id == list.id && $0.source == list.source && $0.kind == list.kind
                    }
                })
            else { return }
            try encoder.encode(snapshot).write(
                to: cachePath(list.id),
                options: [.atomic, .completeFileProtectionUntilFirstUserAuthentication])
            let previous = snapshots[list.id]
            snapshots[list.id] = snapshot
            geoErrors.removeValue(forKey: list.id)
            guard let selected else { return }
            let routing = preferences.routing(for: selected)
            if routing.enabled, routing.lists.contains(where: {
                $0.id == list.id && $0.enabled && $0.source == list.source && $0.kind == list.kind
            }), !snapshot.hasSameRules(as: previous) {
                reapplySelected()
            }
        } catch {
            geoErrors[list.id] = NSLocalizedString(
                (error as? ClientError ?? .networkFailed).rawValue, comment: "")
        }  // Previous valid snapshot is kept on failure.
    }
    func refreshDue() async {
        guard !isPreview, !UITestSupport.enabled else { return }
        defer { scheduleRefresh() }
        for profile in preferences.profiles {
            if profile.subscriptionEnabled
                && Date().timeIntervalSince(
                    profile.subscriptionUpdated ?? .distantPast) >= 86400 {
                await refreshSubscription(profile, manual: false)
            }
        }
        for profile in preferences.splitProfiles {
            let interval =
                Routing.intervals.contains(profile.routing.refreshHours)
                ? profile.routing.refreshHours : 24
            for list in profile.routing.lists where list.enabled {
                let previous = snapshots[list.id]
                if previous == nil
                    || (interval > 0
                        && Date().timeIntervalSince(
                            previous?.updated ?? .distantPast)
                            >= Double(
                                interval * 3600)) {
                    await refresh(list)
                }
            }
        }
    }
    func scheduleRefresh() {
        guard !isPreview, !UITestSupport.enabled else { return }
        var intervals = preferences.splitProfiles.compactMap { profile -> Int? in
            let hours = profile.routing.refreshHours
            if profile.routing.lists.contains(where: { $0.enabled }) && hours > 0 { return hours }
            return nil
        }
        if preferences.profiles.contains(where: { $0.subscriptionEnabled }) { intervals.append(24) }
        let id = "org.freetunnel.ios.refresh"
        BGTaskScheduler.shared.cancel(taskRequestWithIdentifier: id)
        guard let hours = intervals.min() else { return }
        let request = BGAppRefreshTaskRequest(identifier: id)
        request.earliestBeginDate = Date().addingTimeInterval(Double(hours * 3600))
        try? BGTaskScheduler.shared.submit(request)
    }
    func subscribe(_ url: String) {
        do {
            _ = try Subscription.request(url)
            enqueueImports([ImportDocument.Document(toml: nil, subscription: url)])
        } catch { report(error) }
    }
    func refreshSubscription(_ profile: Profile, manual: Bool = true) async {
        let key = "subscription-" + profile.id.uuidString
        guard openDialogs.isEmpty, dialog == nil, confirmation == nil, busy.insert(key).inserted
        else { return }
        defer { busy.remove(key) }
        do {
            let record = try secret(profile)
            guard let url = record.subscription else { throw ClientError.invalidSource }
            let previous = try Configuration(record.toml)
            if !manual && !(previous.endpoint["custom_sni"] as? String ?? "").isEmpty { return }
            let data = try await Downloads.subscription(
                url, trust: SubscriptionTrust(config: previous))
            let text = try Subscription.apply(data, previous: record.toml)
            let changed = try Configuration(text)
            let apply = {
                self.applySubscription(
                    profile, original: record, url: url, text: text, manual: manual)
            }
            if previous.hostname.caseInsensitiveCompare(changed.hostname) != .orderedSame {
                guard manual else {
                    message = "Subscription changed its server. Refresh it to review."
                    return
                }
                confirm(
                    String(
                        format: NSLocalizedString(
                            "The subscription changes the server from %@ to %@. Apply?", comment: ""
                        ), previous.hostname, changed.hostname), actionTitle: "Apply", action: apply
                )
            } else {
                apply()
            }
        } catch { report(error) }
    }
    private func applySubscription(
        _ profile: Profile, original: Secret, url: String, text: String, manual: Bool
    ) {
        do {
            guard var latest = preferences.profiles.first(where: { $0.id == profile.id }),
                openDialogs.isEmpty, dialog == nil
            else { return }
            let current = try secret(latest)
            guard current.toml == original.toml, current.subscription == url else { return }
            try Vault.write(
                encoder.encode(Secret(toml: text, subscription: url)), key: profile.id.uuidString)
            latest.subscriptionUpdated = Date()
            update(latest)
            if selected?.id == profile.id && text != original.toml { reapplySelected() }
            if manual { message = "Subscription updated" }
        } catch { report(error) }
    }
    func detachSubscription(_ profile: Profile) {
        do {
            var record = try secret(profile)
            record.subscription = nil
            try Vault.write(encoder.encode(record), key: profile.id.uuidString)
            var updated = profile
            updated.subscriptionEnabled = false
            updated.subscriptionUpdated = nil
            update(updated)
        } catch { report(error) }
    }
    func configureTunnel(_ networks: NetworkRules, start: Bool) async throws {
        guard loaded, let profile = selected else { throw ClientError.invalidConfig }
        let config = try Configuration(secret(profile).toml)
        let text = try config.tunnel(
            routing: preferences.routing(for: profile), snapshots: snapshots,
            killSwitch: preferences.killSwitch, excludedRoutes: preferences.excludedRoutes,
            verboseLogs: preferences.verboseLogs)
        try await vpn.configure(
            text: text, name: profile.name, preferences: preferences,
            networks: networks, start: start)
    }

    func saveNetworks(_ rules: NetworkRules) async throws {
        guard loaded else { throw ClientError.storageFailed }
        if !isPreview && !UITestSupport.enabled {
            if rules.enabled {
                try await configureTunnel(rules, start: false)
            } else if preferences.networks.enabled {
                try await vpn.disableOnDemand()
            }
        }
        preferences.networks = rules
    }

    func connect() async {
        guard !isPreview, !UITestSupport.enabled, loaded, selected != nil else { return }
        do { try await configureTunnel(preferences.networks, start: true) } catch { report(error) }
    }
}
