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
        if draft.wifi && !input.isEmpty {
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

    private var form: some View {
        VStack(alignment: .leading, spacing: 12) {
            AppSection("Connect VPN on") {
                Toggle("Wi-Fi", isOn: $draft.wifi).accessibilityIdentifier("network-wifi")
                Toggle("Mobile data", isOn: $draft.cellular)
                Toggle("Other networks (including Ethernet)", isOn: $draft.other)
            }
            Text(LocalizedStringKey(draft.enabled
                ? "iOS connects on demand and disconnects on other networks."
                : "Leave all switches off to disable network rules."))
                .font(AppStyle.caption).foregroundStyle(AppStyle.faint)
            if draft.wifi {
                AppSection("Trusted Wi-Fi") {
                    Text("VPN turns off on all networks with the same name.")
                        .font(AppStyle.caption).foregroundStyle(AppStyle.faint)
                    if !draft.trusted.isEmpty {
                        ChipFlow {
                            ForEach(draft.trusted, id: \.self) { name in
                                RuleChip(text: name) { draft.trusted.removeAll { $0 == name } }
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
                if draft.wifi {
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
