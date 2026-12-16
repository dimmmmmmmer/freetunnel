// cppcheck-suppress-file missingIncludeSystem
#include "app/Backend.h"

#include <QCoreApplication>
#include <QStandardPaths>

#include "app/PlatformAutoStart.h"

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
