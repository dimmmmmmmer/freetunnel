// cppcheck-suppress-file missingIncludeSystem
#pragma once

#include <cstdlib>
#include <functional>
#include <string>
#include <utility>

#include "net/network_manager.h"
#include "vpn/vpn.h"

namespace ag {

class AutoNetworkMonitor {
public:
    explicit AutoNetworkMonitor(std::function<void(VpnNetworkState)> notify, std::string boundIf)
        : m_notify(std::move(notify)), m_boundIf(std::move(boundIf))
    {
    }

    // What the real start() does to the outbound interface, and nothing else:
    // an override names the adapter (by index, as the wrapper passes it on
    // Windows); without one the core takes the adapter it detects as active,
    // and leaves the setting alone when it detects none.
    bool start()
    {
        const uint32_t idx = m_boundIf.empty()
                ? vpn_win_detect_active_if()
                : static_cast<uint32_t>(std::strtoul(m_boundIf.c_str(), nullptr, 10));
        if (idx != 0)
            vpn_network_manager_set_outbound_interface(idx);
        if (std::getenv("FT_TEST_MONITOR_OFFLINE"))
            m_notify(VPN_NS_NOT_CONNECTED);
        return true;
    }
    void stop() {}

private:
    std::function<void(VpnNetworkState)> m_notify;
    std::string m_boundIf;
};

} // namespace ag
