import FreeTunnelCore
import Network
import NetworkExtension
import SwiftUI

/// Observe only while Home is visible. iOS remains the sole owner of VPN On Demand.
struct NetworkStatusView: View {
    let rules: NetworkRules
    let enabled: Bool?
    let preview: Bool
    @Environment(\.scenePhase) private var phase
    @State private var message: LocalizedStringKey?

    var body: some View {
        Group {
            if enabled == false {
                Text("Network rules are off in iOS")
            } else if let message {
                Text(message)
            } else {
                Text("iOS manages VPN by network")
            }
        }
        .task(id: Observation(rules: rules, enabled: enabled, phase: phase)) {
            message = nil
            if preview {
                explain(.wifi, ssid: "Home")
                return
            }
            guard enabled == true, phase == .active else { return }
            let monitor = NWPathMonitor()
            let paths = AsyncStream<Network.NWPath>(bufferingPolicy: .bufferingNewest(1)) { stream in
                stream.onTermination = { _ in monitor.cancel() }
                monitor.pathUpdateHandler = { path in stream.yield(path) }
                monitor.start(queue: DispatchQueue(label: "org.freetunnel.networkStatus"))
            }
            defer { monitor.cancel() }
            for await path in paths {
                guard !Task.isCancelled else { break }
                message = nil
                if path.status == .unsatisfied {
                    message = "Waiting for a network"
                } else if path.usesInterfaceType(.wifi) {
                    var name: String?
                    if rules.shouldConnect(on: .wifi) == nil {
                        name = await NEHotspotNetwork.fetchCurrent()?.ssid
                    }
                    guard !Task.isCancelled else { break }
                    explain(.wifi, ssid: name)
                } else {
                    explain(path.usesInterfaceType(.cellular) ? .cellular : .any)
                }
            }
        }
    }

    private struct Observation: Equatable {
        let rules: NetworkRules
        let enabled: Bool?
        let phase: ScenePhase
    }

    private func explain(_ link: NetworkRules.Link, ssid: String? = nil) {
        guard rules.shouldConnect(on: link, ssid: ssid) == false else { return }
        message = rules.through ? "This network is not selected for VPN" : "This network bypasses VPN"
    }
}
