import FreeTunnelCore
import NetworkExtension
import SwiftUI

struct NetworkSettingsView: View {
    @ObservedObject var state: AppState
    @State private var draft: NetworkRules
    @State private var input = ""
    @State private var busy = false
    @State private var feedback: LocalizedStringKey?

    init(state: AppState) {
        self.state = state
        _draft = State(initialValue: state.preferences.networks)
    }

    private func close() {
        if !busy { state.dialog = nil }
    }

    @discardableResult
    private func add(_ name: String) -> Bool {
        guard draft.add(name) else {
            feedback = "Enter a Wi-Fi name up to 32 bytes."
            return false
        }
        feedback = nil
        return true
    }

    private func submit() {
        if add(input) { input = "" }
    }

    private func addCurrent() {
        busy = true
        Task { @MainActor in
            defer { busy = false }
            guard let network = await NEHotspotNetwork.fetchCurrent() else {
                feedback = "Wi-Fi name unavailable. Enter it manually."
                return
            }
            add(network.ssid)
        }
    }

    private func save() {
        if draft.enabled && !draft.selected.wifi && !input.isEmpty {
            guard add(input) else { return }
            input = ""
        }
        guard !draft.enabled || state.selected != nil else {
            feedback = "Select a server first"
            return
        }
        busy = true
        Task { @MainActor in
            defer { busy = false }
            do {
                try await state.saveNetworks(draft)
                state.dialog = nil
            } catch { state.report(error) }
        }
    }

    private var wifiSection: some View {
        AppSection("Wi-Fi networks") {
            Text("iOS uses exact Wi-Fi names. The disconnect delay cannot be set.")
                .font(AppStyle.caption).foregroundStyle(AppStyle.faint)
            if !draft.selected.names.isEmpty {
                ChipFlow {
                    ForEach(draft.selected.names, id: \.self) { name in
                        RuleChip(text: name) { draft.selected.names.removeAll { $0 == name } }
                    }
                }
            }
            HStack(spacing: 8) {
                TextField("Wi-Fi network name", text: $input)
                    .textFieldStyle(AppFieldStyle()).autocorrectionDisabled()
                    .textInputAutocapitalization(.never).submitLabel(.done).onSubmit(submit)
                    .accessibilityIdentifier("network-name")
                Button(action: submit) { Image(systemName: "plus") }
                    .accessibilityLabel("Add Wi-Fi by name")
                    .accessibilityIdentifier("network-plus")
            }
        }
    }

    private var form: some View {
        VStack(alignment: .leading, spacing: 12) {
            Toggle("Enable auto-connect", isOn: $draft.enabled)
                .accessibilityIdentifier("network-enabled")
            if draft.enabled {
                AppPicker(
                    title: "Mode",
                    selection: Binding(
                        get: { draft.through },
                        set: { through in
                            if !input.isEmpty && !add(input) { return }
                            input = ""
                            feedback = nil
                            draft.through = through
                        }),
                    options: [.init(false, "Bypass VPN"), .init(true, "Through VPN")],
                    previewID: "network-mode")
                Text(LocalizedStringKey(draft.through
                    ? "VPN connects only on selected networks and disconnects everywhere else."
                    : "VPN disconnects on selected networks and connects everywhere else."))
                    .font(AppStyle.caption).foregroundStyle(AppStyle.faint)
                Toggle("All Wi-Fi networks", isOn: Binding(
                    get: { draft.selected.wifi },
                    set: { all in
                        if all && !input.isEmpty && !add(input) { return }
                        input = ""
                        draft.selected.wifi = all
                    }))
                    .accessibilityIdentifier("network-wifi")
                Toggle("Mobile data", isOn: $draft.selected.cellular)
                Toggle("Other networks (including Ethernet)", isOn: $draft.selected.other)
            }
            if draft.enabled && !draft.selected.wifi {
                wifiSection
            }
            if let feedback { Text(feedback).font(AppStyle.caption).foregroundStyle(AppStyle.danger) }
        }
    }

    var body: some View {
        AppDialog(title: "Auto-connect", close: close) {
            ViewThatFits(in: .vertical) {
                form.fixedSize(horizontal: false, vertical: true)
                ScrollView { form }
            }
            HStack(spacing: 10) {
                if draft.enabled && !draft.selected.wifi {
                    Button("Add current network", action: addCurrent)
                        .accessibilityIdentifier("network-current")
                }
                Spacer(minLength: 0)
                Button("Save", action: save).buttonStyle(AppButtonStyle(primary: true, dialog: true))
                    .accessibilityIdentifier("network-save")
            }
        }.disabled(busy)
    }
}
