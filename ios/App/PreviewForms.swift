import SwiftUI

struct PreviewForms: ViewModifier {
    @ObservedObject var state: AppState
    func body(content: Content) -> some View {
        content.task {
            #if DEBUG
                guard state.isPreview else { return }
                switch ProcessInfo.processInfo.environment["FT_PREVIEW_FORM"] {
                case "networks", "networks-through":
                    state.preferences.networks.enabled = true
                    state.preferences.networks.through =
                        ProcessInfo.processInfo.environment["FT_PREVIEW_FORM"] == "networks-through"
                    state.preferences.networks.included.names = ["Cafe"]
                    state.preferences.networks.excluded.cellular = true
                    state.preferences.networks.excluded.names = ["Home", "Studio"]
                    state.dialog = .networks
                case "import": state.openAddMenu = true
                case "subscription": state.dialog = .subscription
                case "new-server": state.dialog = .server(nil)
                case "edit-server": state.dialog = .server(state.selected?.id)
                default: break
                }
            #endif
        }
    }
}
