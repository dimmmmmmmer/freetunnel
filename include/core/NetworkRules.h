// cppcheck-suppress-file missingIncludeSystem
#pragma once

#include <QStringList>
#include <array>
#include <optional>

namespace freetunnel {

enum class Transport { Unknown, Offline, Wifi, Mobile, Ethernet };

struct NetworkLink {
    Transport type = Transport::Unknown;
    QString identity;
    QString ssid;
    bool recognizable = true; // Can this link be identified after a disconnect?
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

// Match the entire SSID by Unicode scalar. Punctuation other than * and ?
// stays literal (in particular, brackets and slashes are common in SSIDs).
inline bool matchesWifiPattern(const QString &pattern, const QString &name)
{
    if (!validWifiName(name) || !validWifiName(pattern)) return false;
    const auto input = name.toUcs4();
    std::array<bool, 33> matched{true}; // At most 32 UTF-8 bytes.
    for (const auto token : pattern.toUcs4()) {
        if (token == U'*') {
            for (qsizetype i = 0; i < input.size(); ++i)
                matched[i + 1] = matched[i + 1] || matched[i];
        } else {
            for (qsizetype i = input.size(); i > 0; --i)
                matched[i] = matched[i - 1] && (token == U'?' || token == input[i - 1]);
            matched[0] = false;
        }
    }
    return matched[input.size()];
}

inline int networkDelay(int seconds, int fallback = 10)
{
    switch (seconds) {
    case 0: case 5: case 10: case 30: case 60: case 300: return seconds;
    default: return fallback;
    }
}

struct NetworkSelection {
    bool wifi = false;
    bool mobile = false;
    bool ethernet = false;
    QStringList names;
    QStringList patterns{};
    bool operator==(const NetworkSelection &) const = default;

    bool matches(const NetworkLink &link) const {
        if (link.type == Transport::Wifi) {
            if (wifi) return true;
            if (!validWifiName(link.ssid)) return false;
            if (names.contains(link.ssid)) return true;
            for (const auto &pattern : patterns) {
                if (matchesWifiPattern(pattern, link.ssid)) return true;
            }
            return false;
        }
        return (link.type == Transport::Mobile && mobile)
            || (link.type == Transport::Ethernet && ethernet);
    }
};

struct NetworkRules {
    bool active = false;
    bool through = false;
    NetworkSelection excluded;
    NetworkSelection included;
    int delaySeconds = 10; // Existing Wi-Fi bypass preference.
    int connectDelaySeconds = 0;
    bool operator==(const NetworkRules &) const = default;
    const NetworkSelection &selected() const { return through ? included : excluded; }
    bool needsName() const { return !selected().wifi && (!selected().names.isEmpty() || !selected().patterns.isEmpty()); }
    bool shouldConnect(const NetworkLink &link) const { return through == selected().matches(link); }
};

// Apply a policy once per physical network. A manual connect or disconnect
// (including one while the first sample is pending) wins until a change.
class NetworkMonitor {
public:
    void manual(bool on = false)
    {
        if (m_pending) m_last = m_pending;
        cancelPending();
        m_skipFirst = !m_last;
        m_manual = true;
        m_status = on ? QString{} : QStringLiteral("manual");
    }

    bool manualChoice() const { return m_manual; }
    int secondsRemaining(qint64 now) const
    {
        return m_deadline > now ? int((m_deadline - now + 999) / 1000) : 0;
    }
    QString status() const { return m_status; }
    qint64 deadline() const { return m_deadline; }
    void cancelPending() { m_pending.reset(); m_deadline = 0; }

    std::optional<bool> observe(const NetworkLink &link, const NetworkRules &rules,
                                bool running = false, qint64 now = 0)
    {
        if (!available(link, rules)) return {};
        if (m_skipFirst) {
            m_skipFirst = false;
            m_last = link;
        }
        if (link != m_last) m_manual = false;
        if (m_manual) return {};

        const bool connect = rules.shouldConnect(link);
        m_status = connect ? QString{} : explanation(link, rules);
        if (link == m_last) {
            cancelPending();
            return {};
        }
        if (waiting(link, rules, connect, running, now)) {
            if (m_deadline) m_status = connect ? QStringLiteral("delay") : QStringLiteral("stopDelay");
            return {};
        }
        m_last = link;
        cancelPending();
        return connect;
    }

private:
    bool available(const NetworkLink &link, const NetworkRules &rules)
    {
        if (rules.active && link.type != Transport::Unknown && link.type != Transport::Offline)
            return true;
        cancelPending();
        // A brief outage is not a switch to another network. Keep an override
        // only if the next sample can positively identify the same Wi-Fi.
        const bool knownWifi = m_manual && m_last && m_last->type == Transport::Wifi && m_last->recognizable;
        if (link.type == Transport::Offline && !knownWifi) {
            m_last.reset();
            m_manual = false;
        }
        if (!m_manual) m_status = rules.active ? QStringLiteral("waiting") : QString{};
        return false;
    }

    static QString explanation(const NetworkLink &link, const NetworkRules &rules)
    {
        if (link.type == Transport::Wifi && rules.needsName() && !validWifiName(link.ssid))
            return QStringLiteral("unknown");
        return rules.through ? QStringLiteral("unselected") : QStringLiteral("bypass");
    }

    bool waiting(const NetworkLink &link, const NetworkRules &rules, bool connect,
                 bool running, qint64 now)
    {
        const bool changed = m_pending != link;
        m_pending = link;
        // Preserve the two-sample stop guard on transient routes.
        if (link.type != Transport::Wifi || connect == running) {
            m_deadline = 0;
            return !connect && changed;
        }
        if (connect != rules.through) return false;
        const int seconds = connect ? rules.connectDelaySeconds : rules.delaySeconds;
        if (changed || !m_deadline) m_deadline = now + 1000 * seconds;
        return now < m_deadline;
    }

    std::optional<NetworkLink> m_last;
    std::optional<NetworkLink> m_pending;
    qint64 m_deadline = 0;
    QString m_status;
    bool m_manual = false;
    bool m_skipFirst = false;
};

NetworkLink currentNetwork(bool readName);
#ifdef Q_OS_MACOS
void requestWifiAccess();
bool wifiAuthorized();
#endif

} // namespace freetunnel
