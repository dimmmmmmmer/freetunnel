import FreeTunnelCore
import SwiftUI

struct DomainRouteView: View {
    @ObservedObject var state: AppState
    @State private var domain = ""
    @State private var route: DomainRoute?
    @State private var error: LocalizedStringKey?
    @FocusState private var focused: Bool
    private var name: String { state.preferences.activeSplitProfile }
    private var profileLabel: String {
        name == "Default" ? NSLocalizedString("Default", comment: "") : name
    }
    // Clear stale results as the edit arrives. A deferred onChange can run
    // after Return and discard the result for the just-submitted hostname.
    private var input: Binding<String> {
        Binding(
            get: { domain },
            set: { value in
                guard value != domain else { return }
                domain = value
                route = nil
                error = nil
            })
    }
    private func check() {
        focused = false
        error = nil
        route = nil
        guard let routing = state.preferences.splitProfiles.first(where: { $0.name == name })?.routing
        else { return }
        do {
            route = try DomainRoute.preview(domain, routing: routing, snapshots: state.snapshots)
        } catch ClientError.emptyList {
            error = "Download the VPN geo list first"
        } catch ClientError.tooLarge {
            error = "Geo lists exceed the size limit"
        } catch {
            self.error = "Enter a domain or a single IP address"
        }
    }
    private func reason(_ result: DomainRoute) -> Text {
        switch result.reason {
        case .manual(let rule): return Text("Manual rule · \(rule)")
        case .list(let list): return Text("Geo list · \(list)")
        case .standard: return Text("Default route")
        case .fallback: return Text("No usable VPN rules")
        case .disabled: return Text("Split tunneling is off")
        }
    }
    private func close() { state.dialog = nil }
    var body: some View {
        AppDialog(title: "Check route", close: close) {
            ContentSizedScrollView {
                VStack(alignment: .leading, spacing: 10) {
                    Text("Profile · \(profileLabel)").font(AppStyle.label).foregroundStyle(AppStyle.secondary)
                    HStack(spacing: 8) {
                        TextField("Domain or IP address", text: input).textFieldStyle(AppFieldStyle())
                            .autocorrectionDisabled().textInputAutocapitalization(.never).keyboardType(.URL)
                            .focused($focused).accessibilityIdentifier("route-domain")
                            .submitLabel(.done).onSubmit(check)
                        Button("Check", action: check).buttonStyle(AppButtonStyle(primary: true, dialog: true))
                            .accessibilityIdentifier("route-submit")
                    }
                    if let route {
                        VStack(alignment: .leading, spacing: 4) {
                            Text(route.direction == .vpn ? "Through VPN" : "Bypass VPN")
                                .accessibilityIdentifier("route-result")
                            reason(route).font(AppStyle.label).foregroundStyle(AppStyle.secondary)
                        }
                    }
                    if let error { Text(error).font(AppStyle.caption).foregroundStyle(AppStyle.danger) }
                    Text("Only rules matching this domain or IP address are checked.")
                        .font(AppStyle.caption).foregroundStyle(AppStyle.secondary)
                }.frame(maxWidth: .infinity, alignment: .leading)
            }
        }
    }
}
