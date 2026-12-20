// cppcheck-suppress-file missingIncludeSystem
// iphlpapi exposes the NetIO adapter APIs only after the socket address types.
// clang-format off
#include <winsock2.h>
#include <ws2ipdef.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <wlanapi.h>
// clang-format on

#include <QUuid>

#include "core/NetworkRules.h"
#include "core/NetBind.h"

namespace freetunnel {

static QString wifiName(const GUID &guid)
{
    DWORD version = 0;
    HANDLE handle = nullptr;
    if (WlanOpenHandle(2, nullptr, &version, &handle) != ERROR_SUCCESS) return {};

    DWORD size = 0;
    void *data = nullptr;
    QString name;
    if (WlanQueryInterface(handle, &guid, wlan_intf_opcode_current_connection, nullptr,
                           &size, &data, nullptr) == ERROR_SUCCESS) {
        if (data && size >= sizeof(WLAN_CONNECTION_ATTRIBUTES)) {
            const auto &ssid = static_cast<WLAN_CONNECTION_ATTRIBUTES *>(data)->wlanAssociationAttributes.dot11Ssid;
            if (ssid.uSSIDLength <= sizeof(ssid.ucSSID))
                name = wifiNameFromBytes(QByteArray(reinterpret_cast<const char *>(ssid.ucSSID), ssid.uSSIDLength));
        }
        WlanFreeMemory(data);
    }
    WlanCloseHandle(handle, nullptr);
    return name;
}

NetworkLink currentNetwork(bool readName)
{
    const int index = windowsDefaultRouteInterface();
    if (index <= 0) return {Transport::Offline, {}, {}};
    MIB_IF_ROW2 adapter{};
    adapter.InterfaceIndex = static_cast<NET_IFINDEX>(index);
    if (GetIfEntry2(&adapter) != NO_ERROR) return {};
    // A different wireless network can reuse the same adapter index.
    const auto id = QString::number(index) + QUuid(adapter.NetworkGuid).toString();
    switch (adapter.Type) {
    case IF_TYPE_IEEE80211:
        return {Transport::Wifi, id, readName ? wifiName(adapter.InterfaceGuid) : QString{},
                !QUuid(adapter.NetworkGuid).isNull()};
    case IF_TYPE_WWANPP:
    case IF_TYPE_WWANPP2:
        return {Transport::Mobile, id, {}};
    case IF_TYPE_ETHERNET_CSMACD:
        return {Transport::Ethernet, id, {}};
    default:
        return {};
    }
}

} // namespace freetunnel
