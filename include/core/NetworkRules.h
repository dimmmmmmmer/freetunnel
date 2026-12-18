// cppcheck-suppress-file missingIncludeSystem
#pragma once

#include <QStringList>
#include <optional>

namespace freetunnel {

enum class Transport { Unknown, Offline, Wifi, Mobile, Ethernet };

struct NetworkLink {
    Transport type = Transport::Unknown;
    QString identity;
    QString ssid;
    bool operator==(const NetworkLink &) const = default;
};

inline bool validWifiName(const QString &name)
{
    if (name.trimmed().isEmpty() || name.toUtf8().size() > 32)
        return false;
    for (const QChar ch : name) {
        if (ch.category() == QChar::Other_Control)
            return false;
    }
    return true;
}

// Do not match the Unicode replacement character against a non-UTF-8 SSID.
inline QString wifiNameFromBytes(const QByteArray &bytes)
{
    const auto name = QString::fromUtf8(bytes);
    return validWifiName(name) && name.toUtf8() == bytes ? name : QString{};
}

struct NetworkSelection {
    bool wifi = false;
    bool mobile = false;
    bool ethernet = false;
    QStringList names;
    bool operator==(const NetworkSelection &) const = default;

    bool matches(const NetworkLink &link) const {
        if (link.type == Transport::Wifi)
            return wifi || (validWifiName(link.ssid) && names.contains(link.ssid));
        return (link.type == Transport::Mobile && mobile)
            || (link.type == Transport::Ethernet && ethernet);
    }
};

struct NetworkRules {
    bool active = false;
    bool through = false;
    NetworkSelection excluded;
    NetworkSelection included;
    bool operator==(const NetworkRules &) const = default;
    const NetworkSelection &selected() const { return through ? included : excluded; }
    bool needsName() const { return !selected().wifi && !selected().names.isEmpty(); }
    bool shouldConnect(const NetworkLink &link) const { return through == selected().matches(link); }
};

// Apply a policy once per physical network. A manual connect or disconnect
// (including one while the first sample is pending) wins until a change.
class NetworkMonitor {
public:
    void manual() { if (!m_last) m_skipFirst = true; }

    std::optional<bool> observe(const NetworkLink &link, const NetworkRules &rules)
    {
        if (!rules.active || link.type == Transport::Unknown)
            return {};
        if (link.type == Transport::Offline) {
            m_last.reset();
            m_pending.reset();
            return {};
        }
        // Never tear down a working tunnel for a transient intermediate route.
        if (link == m_last) {
            m_pending.reset();
            return {};
        }
        const bool connect = rules.shouldConnect(link);
        if (!connect && m_pending != link) {
            m_pending = link;
            return {};
        }
        m_last = link;
        m_pending.reset();
        if (m_skipFirst) {
            m_skipFirst = false;
            return {};
        }
        return connect;
    }

private:
    std::optional<NetworkLink> m_last;
    std::optional<NetworkLink> m_pending;
    bool m_skipFirst = false;
};

NetworkLink currentNetwork(bool readName);
#ifdef Q_OS_MACOS
void requestWifiAccess();
#endif

} // namespace freetunnel
