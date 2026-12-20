// cppcheck-suppress-file missingIncludeSystem
#include "app/Backend.h"

#include <QCoreApplication>
#include <QStandardPaths>
#include <QScopedValueRollback>
#include <chrono>
#include <QFutureWatcher>
#include <QtConcurrent/QtConcurrentRun>

#include "app/PlatformAutoStart.h"

QVariantMap Backend::networkRules() const
{
    const auto &rules = m_settings.networks;
    const auto selection = [](const freetunnel::NetworkSelection &list) -> QVariantMap {
        return {{"wifi", list.wifi}, {"mobile", list.mobile}, {"ethernet", list.ethernet}, {"names", list.names},
                {"patterns", list.patterns}};
    };
    return {{"active", rules.active}, {"through", rules.through}, {"delaySeconds", rules.delaySeconds},
            {"connectDelaySeconds", rules.connectDelaySeconds},
            {"excluded", selection(rules.excluded)}, {"included", selection(rules.included)}};
}

bool Backend::validWifiName(const QString &name) const
{
    return freetunnel::validWifiName(name);
}

bool Backend::saveNetworks(const QVariantMap &draft)
{
    const auto selection = [](const QVariantMap &list) {
        QStringList names = list.value("names").toStringList();
        names.removeDuplicates();
        QStringList patterns = list.value("patterns").toStringList();
        patterns.removeDuplicates();
        return freetunnel::NetworkSelection{list.value("wifi").toBool(), list.value("mobile").toBool(),
                                             list.value("ethernet").toBool(), names, patterns};
    };
    const freetunnel::NetworkRules rules{draft.value("active").toBool(), draft.value("through").toBool(),
        selection(draft.value("excluded").toMap()), selection(draft.value("included").toMap()),
        freetunnel::networkDelay(draft.value("delaySeconds", 10).toInt()),
        freetunnel::networkDelay(draft.value("connectDelaySeconds", 0).toInt(), 0)};
    for (const auto *list : {&rules.included, &rules.excluded}) {
        for (const QString &name : list->names + list->patterns) {
            if (!freetunnel::validWifiName(name)) return false;
        }
    }
    if (rules == m_settings.networks) return true;
    ++m_networkRevision;
    // A timing-only edit must not end a manual choice on the current network.
    m_settings.networks.connectDelaySeconds = rules.connectDelaySeconds;
    m_settings.networks.delaySeconds = rules.delaySeconds;
    if (rules != m_settings.networks) {
        m_networkMonitor = {};
        emit networkStatusChanged();
    } else {
        m_networkMonitor.cancelPending();
    }
    m_settings.networks = rules;
    m_autoConnectTimer.stop();
    m_networkTimer.stop();
    persistSettings();
    emit settingsChanged();
    if (rules.active) {
#ifdef Q_OS_MACOS
        if (rules.needsName()) freetunnel::requestWifiAccess();
#endif
        m_networkTimer.start();
        refreshNetwork();
    }
    return true;
}

void Backend::requestCurrentWifi()
{
#ifdef Q_OS_MACOS
    freetunnel::requestWifiAccess();
#endif
    auto *watcher = new QFutureWatcher<freetunnel::NetworkLink>(this);
    connect(watcher, &QFutureWatcherBase::finished, this, [this, watcher] {
        watcher->deleteLater();
        emit currentWifiReady(watcher->result().ssid);
    });
    watcher->setFuture(QtConcurrent::run(freetunnel::currentNetwork, true));
}

static qint64 networkTime()
{
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

int Backend::networkSeconds() const
{
    return m_networkMonitor.secondsRemaining(networkTime());
}

void Backend::resumeNetworkRules()
{
    if (!m_settings.networks.active || !networkManual()) return;
    ++m_networkRevision;
    m_networkMonitor = {};
    emit networkStatusChanged();
    refreshNetwork();
}

void Backend::refreshNetwork()
{
    const auto &rules = m_settings.networks;
    if (!rules.active || m_networkBusy || m_quitting) return;
    m_networkBusy = true;
    auto *watcher = new QFutureWatcher<freetunnel::NetworkLink>(this);
    connect(watcher, &QFutureWatcherBase::finished, this, [this, watcher, revision = m_networkRevision] {
        watcher->deleteLater();
        m_networkBusy = false;
        if (revision == m_networkRevision) applyNetwork(watcher->result());
    });
    bool readName = rules.needsName();
#ifdef Q_OS_MACOS
    readName = readName || freetunnel::wifiAuthorized();
#endif
    watcher->setFuture(QtConcurrent::run(freetunnel::currentNetwork, readName));
}

void Backend::applyNetwork(const freetunnel::NetworkLink &link)
{
    if (m_quitting || m_disconnecting || m_reapplying || m_activePath.isEmpty()) return;
    using namespace std::chrono;
    const auto now = networkTime();
    const auto deadline = m_networkMonitor.deadline();
    const auto status = networkStatus();
    const bool manual = networkManual();
    const auto action = m_networkMonitor.observe(link, m_settings.networks, m_connected || m_connecting, now);
    if (status != networkStatus() || manual != networkManual() || deadline != m_networkMonitor.deadline())
        emit networkStatusChanged();
    const auto due = m_networkMonitor.deadline();
    if (due > now && due != deadline) {
        // Never switch VPN from a timer alone. Re-sample the physical network.
        QTimer::singleShot(milliseconds(due - now), Qt::PreciseTimer, this, &Backend::refreshNetwork);
    }
    if (!action.has_value()) return;
    const QScopedValueRollback<bool> applying(m_applyingNetwork, true);
    if (*action) connectVpn();
    else disconnectVpn();
}

QString Backend::logPath() const {
    if (!m_settings.log_path.isEmpty())
        return m_settings.log_path;
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
            + QStringLiteral("/freetunnel.log");
}

void Backend::setLoggingEnabled(bool v) {
    if (m_settings.logging_enabled == v)
        return;
    m_settings.logging_enabled = v;
    persistSettings();
    m_client.setSessionLogging(v);
    emit settingsChanged();
}

void Backend::setVerboseLogs(bool v) {
    if (m_settings.verbose_logs == v)
        return;
    m_settings.verbose_logs = v;
    persistSettings();
    emit settingsChanged();
    // Apply the new level live over IPC — no need to drop the tunnel for a logging
    // preference. A fresh connect also picks it up via the config TOML.
    m_client.setLogLevel(v ? QStringLiteral("info") : QStringLiteral("warn"));
}

// cppcheck-suppress functionStatic
bool Backend::autoStart() const {
    return freetunnel::platformAutoStartEnabled();
}

void Backend::setAutoStart(bool v) {
    freetunnel::setPlatformAutoStart(v);
    emit settingsChanged();
}

void Backend::persistSettings()
{
    // One retry chain only. Each attempt writes the latest snapshot, never an
    // old copy of a profile or mode that may have changed in the meantime.
    if (m_saveRetry.isActive()) return;
    m_saveAttempt = 0;
    trySaveSettings();
}

void Backend::trySaveSettings()
{
    if (saveAppSettings(m_settings)) {
        m_saveErrorShown = false;
    } else if (m_saveAttempt < 3) {
        m_saveRetry.start(500 << m_saveAttempt);
        ++m_saveAttempt;
    } else if (!m_saveErrorShown) {
        m_saveErrorShown = true;
        emit errorOccurred(tr("Could not save settings. Changes may be lost when you quit."));
    }
}

void Backend::setLanguage(const QString &v) {
    if (m_settings.language == v) return;
    m_settings.language = v; persistSettings(); emit settingsChanged(); emit languageChanged(v);
}
void Backend::setThemeMode(const QString &v) {
    if (m_settings.theme_mode == v) return;
    m_settings.theme_mode = v; persistSettings(); emit settingsChanged();
}
void Backend::setAutoConnect(bool v) {
    if (m_settings.auto_connect_on_start == v) return;
    m_settings.auto_connect_on_start = v; persistSettings(); emit settingsChanged();
}
void Backend::setMinimizeToTray(bool v) {
    if (m_settings.minimize_to_tray == v) return;
    m_settings.minimize_to_tray = v; persistSettings(); emit settingsChanged();
}
void Backend::setDnsThroughVpn(bool enabled)
{
    if (m_settings.dns_through_vpn == enabled) return;
    m_settings.dns_through_vpn = enabled;
    persistSettings();
    m_client.setPrivacyRouting(enabled, m_settings.stun_through_vpn);
    emit settingsChanged();
}

void Backend::setStunThroughVpn(bool enabled)
{
    if (m_settings.stun_through_vpn == enabled) return;
    m_settings.stun_through_vpn = enabled;
    persistSettings();
    m_client.setPrivacyRouting(m_settings.dns_through_vpn, enabled);
    emit settingsChanged();
}

void Backend::setKillSwitch(bool v) {
    if (m_settings.killswitch_enabled == v) return;
    m_settings.killswitch_enabled = v; persistSettings();
    m_client.setKillSwitch(v);
    reapplyIfConnected();
    emit settingsChanged();
}
// Travels and applies exactly like the kill switch itself: the helper decides
// what the core gets, and the ports are fixed when the tunnel is built, so a live
// session is rebuilt with them.
void Backend::setKillSwitchPortsFromConfig(bool v) {
    if (m_settings.killswitch_ports_from_config == v) return;
    m_settings.killswitch_ports_from_config = v; persistSettings();
    m_client.setKillSwitchPortsFromConfig(v);
    reapplyIfConnected();
    emit settingsChanged();
}
