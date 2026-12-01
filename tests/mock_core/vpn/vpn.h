// cppcheck-suppress-file missingIncludeSystem
// Minimal mock of the TrustTunnel core API surface used by the Qt wrapper
// (src/vpn/qt_trusttunnel_*). Lets tests compile QtTrustTunnelClient without
// the native core and drive its state machine via mockcore::Controller.
#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>

// Where the real vpn.h gets ag::Logger and ag::LogLevel from, too.
#include "common/logger.h"

#ifdef _WIN32
#include <winsock2.h>
// sockaddr_in6 lives here, not in winsock2.h — the static_assert below needs it.
#include <ws2tcpip.h>
#else
#include <netinet/in.h>
#include <sys/socket.h>
#endif

namespace ag {

enum VpnSessionState {
    VPN_SS_DISCONNECTED,
    VPN_SS_CONNECTING,
    VPN_SS_CONNECTED,
    VPN_SS_RECOVERING,
    VPN_SS_WAITING_RECOVERY,
    VPN_SS_WAITING_FOR_NETWORK,
};

enum VpnNetworkState {
    VPN_NS_CONNECTED,
    VPN_NS_NOT_CONNECTED,
};

enum VpnErrorCode {
    VPN_EC_NOERROR = 0,
    VPN_EC_ERROR,
    VPN_EC_INVALID_SETTINGS,
    VPN_EC_ADDR_IN_USE,
    VPN_EC_INVALID_STATE,
    VPN_EC_AUTH_REQUIRED,
    VPN_EC_LOCATION_UNAVAILABLE,
    VPN_EC_CERTIFICATE_VERIFICATION_FAILED,
    // Core 1.3: inserted here, so the three after it moved up by one. Fatal, like
    // a failed verification. The numbers only ever cross the helper's IPC as
    // names (qt_trusttunnel_format_vpn_error), but the order is the real one.
    VPN_EC_CERTIFICATE_NOT_YET_VALID,
    VPN_EC_EVENT_LOOP_FAILURE,
    VPN_EC_INITIAL_CONNECT_FAILED,
    VPN_EC_FATAL_CONNECTIVITY_ERROR,
};

// What the client may answer to a connect request. Mirrors the core enum; the
// two forced values are what per-app rules use to override the mode.
enum VpnConnectAction {
    VPN_CA_DEFAULT,
    VPN_CA_FORCE_BYPASS,
    VPN_CA_FORCE_REDIRECT,
    VPN_CA_REJECT,
};

enum VpnFilteredConnectionAction {
    VPN_FCA_BYPASS,
    VPN_FCA_TUNNEL,
    VPN_FCA_REJECT,
};

enum VpnMode {
    VPN_MODE_GENERAL,
    VPN_MODE_SELECTIVE,
};

struct VpnError {
    int code = VPN_EC_NOERROR;
    const char *text = nullptr;
};

struct VpnStateChangedEvent {
    VpnSessionState state = VPN_SS_DISCONNECTED;
    VpnError error;
    struct {
        VpnError error;
    } waiting_recovery_info;
};

struct MockIoChunk {
    size_t iov_len = 0;
};

struct VpnClientOutputEvent {
    struct {
        size_t chunks_num = 0;
        const MockIoChunk *chunks = nullptr;
    } packet;
};

struct VpnTunnelConnectionStatsEvent {
    uint64_t upload = 0;
    uint64_t download = 0;
};

// Mirrors the real ag::SocketAddressStorage: a POD laid out like a sockaddr,
// family first, padded to the size of sockaddr_in6. No accessors — the real one
// has none either, and a mock that offered one would let code compile here and
// fail on the real header, which is exactly what happened once.
struct SocketAddressStorage {
#ifdef __APPLE__
    uint8_t sa_len;
    uint8_t sa_family;
#else
    uint16_t sa_family;
#endif
    // No member initialisers, exactly as in the library: they would make the
    // type non-trivial and it is memcpy'd like the sockaddr it stands in for.
    uint8_t padding[sizeof(sockaddr_in6) - sizeof(uint16_t)];
};
static_assert(sizeof(SocketAddressStorage) == sizeof(sockaddr_in6));

struct VpnConnectionInfoEvent {
    int action = VPN_FCA_TUNNEL;
    const char *domain = nullptr;
    const SocketAddressStorage *src = nullptr;
    const SocketAddressStorage *dst = nullptr;
};

enum VpnStunPolicy { VPN_STUN_BY_ROUTE, VPN_STUN_THROUGH_VPN, VPN_STUN_BLOCK_OUTSIDE_VPN };

struct SocketProtectEvent {
    int fd = -1;
    const sockaddr *peer = nullptr;
    int result = 0;
};

struct VpnVerifyCertificateEvent {
    const char *cert = nullptr;
    const char *chain = nullptr;
    int result = 0;
};

// Mirrors what vendor/trusttunnel/02-connect-request-handler.patch adds to the
// real wrapper. Kept in step by hand, like the rest of this mock: a test that
// builds against a shape the real header no longer has proves nothing.
struct VpnConnectRequestSnapshot {
    uint64_t id = 0;
    int proto = 0;
    int family = 0;
    uint16_t src_port = 0;
    uint16_t dst_port = 0;
    std::string dst_ip;
    std::string src_ip;
    std::string app_name;
};

struct VpnConnectDecision {
    VpnConnectAction action = VPN_CA_DEFAULT;
    std::string app_name;
    int uid = -1;
    std::optional<uint64_t> routing_generation;
};

struct VpnCallbacks {
    std::function<void(SocketProtectEvent *)> protect_handler;
    std::function<void(VpnVerifyCertificateEvent *)> verify_handler;
    std::function<void(VpnStateChangedEvent *)> state_changed_handler;
    std::function<void(VpnClientOutputEvent *)> client_output_handler;
    std::function<void(VpnTunnelConnectionStatsEvent *)> tunnel_stats_handler;
    std::function<void(VpnConnectionInfoEvent *)> connection_info_handler;
    std::function<void(const VpnConnectRequestSnapshot &, VpnConnectDecision *)> connect_request_handler;
};

// The scripted answer of vpn_win_detect_active_if() below, and how many times it
// was asked: the real one writes a warning to the core's log each time it finds
// nothing.
inline std::atomic<uint32_t> g_mockActiveIf{0};
inline std::atomic<int> g_mockActiveIfLooks{0};

// The core's own pick of the active network adapter. The real one is declared
// in net/utils.h (which the real vpn/vpn.h includes) and exists on Windows only;
// the mock offers it everywhere because the test build compiles the wrapper's
// uplink follower on every platform, so that it is tested where the tests run.
// The wrapper must therefore keep its call behind Q_OS_WIN or the test hooks —
// this mock cannot catch a call outside that guard, the real Linux build will.
inline uint32_t vpn_win_detect_active_if()
{
    ++g_mockActiveIfLooks;
    return g_mockActiveIf.load();
}

} // namespace ag
