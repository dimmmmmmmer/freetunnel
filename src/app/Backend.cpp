// cppcheck-suppress-file missingIncludeSystem
#include "app/Backend.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QThread>

#include <memory>

#include "BackendConfigShared.h"
#include "core/ConfigImport.h"
#include "core/ConfigStore.h"
#include "core/ConfigToml.h"
#include "core/ControlCommand.h"
#include "core/CredentialStore.h"
#include "core/InstanceControl.h"

Backend::Backend(QObject *parent) : QObject(parent) {
    freetunnel::sweepLegacyPlaintextStorage();
    freetunnel::sweepLegacyInstanceAuthFile();
    m_saveRetry.setSingleShot(true);
    connect(&m_saveRetry, &QTimer::timeout, this, &Backend::trySaveSettings);
    m_settings = loadAppSettings();
    resolveSquirrelUpdaterRules();
    reloadConfigs();
    freetunnel::sweepStoredSubscriptionAddresses(m_paths);
    // Its own clean-up, of the links to subscriptions whose config is gone, and
    // with experimental/subscriptions on, its refreshes (BackendSubscriptions.cpp).
    startSubscriptions();
    if (!m_settings.last_config_path.isEmpty() && m_paths.contains(m_settings.last_config_path)) {
        m_activePath = m_settings.last_config_path;
    } else if (!m_paths.isEmpty()) {
        m_activePath = m_paths.first();
    }

    startGeoLists();
    wireVpnClientSignals();
    m_client.setSessionLogging(m_settings.logging_enabled);

    m_ticker.setInterval(1000);
    connect(&m_ticker, &QTimer::timeout, this, [this]() { onStatsTick(); });
    m_ticker.start();

    // Re-check the log size hourly. This used to wait for a fully-down tunnel
    // because the core appended to the same file through its own descriptor —
    // it no longer does, so the trim can run during a long session, which is
    // exactly when the file grows.
    m_logTrimTimer.setInterval(60 * 60 * 1000);
    connect(&m_logTrimTimer, &QTimer::timeout, this, [this]() {
        if (m_settings.logging_enabled)
            trimLogFile();
    });
    m_logTrimTimer.start();

    wireHotkeyLifecycle();

    if (m_settings.logging_enabled) {
        trimLogFile();
        loadLogTail();
        appendLog(QStringLiteral("INFO"),
                  tr("FreeTunnel %1 started").arg(appVersion()));
    }

    // Background update check: badge Settings when a newer release exists.
    QTimer::singleShot(1200, this, [this] { checkForUpdates(false); });

    // Connect on startup if requested (deferred so the window shows first),
    // unless a disconnect is asked for in the meantime: see disconnectVpn().
    m_networkTimer.setInterval(3000);
    connect(&m_networkTimer, &QTimer::timeout, this, &Backend::refreshNetwork);
    if (m_settings.networks.active) {
        m_networkTimer.start();
        QTimer::singleShot(600, this, &Backend::refreshNetwork);
    } else if (m_settings.auto_connect_on_start && !m_activePath.isEmpty()) {
        m_autoConnectTimer.setSingleShot(true);
        connect(&m_autoConnectTimer, &QTimer::timeout, this, &Backend::connectVpn);
        m_autoConnectTimer.start(600);
    }
}

Backend::~Backend()
{
    // The client is a member, and the ones declared after it (the log among them)
    // are gone by the time it is destroyed. Its destructor aborts a live helper
    // socket, which reports Disconnected synchronously, and that used to land in
    // this half-destroyed object and crash. prepareQuit() shuts the client down
    // while everything is alive; a Backend destroyed without it, as a test that
    // stops early does, must not be called back at all.
    m_client.disconnect(this);
    if (m_saveRetry.isActive()) saveAppSettings(m_settings);
}

void Backend::wireVpnClientSignals()
{
    connect(&m_client, &VpnHelperClient::stateChanged, this, &Backend::onVpnClientStateChanged);
    connect(&m_client, &VpnHelperClient::endpointRequestFinished, this, &Backend::onEndpointRequestFinished);
    connect(&m_client, &VpnHelperClient::tunnelStats, this,
            [this](quint64 up, quint64 down) {
                m_accUp += up;
                m_accDown += down;
                if (m_connected) {
                    m_currentSession.up += up;
                    m_currentSession.down += down;
                }
            });
    connect(&m_client, &VpnHelperClient::connectionInfo, this,
            [this](const QString &m) {
                // Internal recovery/watchdog chatter ("recovery: reconnecting", …)
                // just duplicates the state line ("Reconnecting…"); keep it for the
                // verbose log only so a normal reconnect isn't three near-identical
                // lines.
                if (!m_settings.verbose_logs && isInternalVpnError(m))
                    return;
                appendLog(QStringLiteral("INFO"), m);
            });
    connect(&m_client, &VpnHelperClient::connectProgress, this,
            [this](const QString &m) { appendLog(QStringLiteral("INFO"), m); });
    connect(&m_client, &VpnHelperClient::coreLogLine, this,
            [this](const QString &line) { appendCoreLog(line); });
    connect(&m_client, &VpnHelperClient::vpnError, this, &Backend::onVpnErrorReceived);
}

void Backend::clearReapplyingIfDone(VpnHelperClient::State st, bool nowConnected)
{
    if (m_reapplying && (nowConnected || st == VpnHelperClient::State::Error))
        m_reapplying = false;
}

void Backend::applyVpnClientState(VpnHelperClient::State st)
{
    const bool nowConnected = st == VpnHelperClient::State::Connected;
    const bool ready = nowConnected && !m_endpointAckPending && !m_awaitingToml;
    if (m_connected != ready) {
        if (ready) {
            m_session.restart();
            m_currentSession = {};
            m_peakDown = m_peakUp = 0;
        } else {
            m_currentSession.duration = sessionTime();
            m_lastSession = m_currentSession;
        }
        m_accUp = m_accDown = 0;
        m_downRate = m_upRate = 0;
        m_speedHistory.clear();
    }
    m_connected = ready;
    clearReapplyingIfDone(st, nowConnected);
    // A config-switch / rule-reapply teardown is the first half of a reconnect,
    // not an "Off" state. Reporting connected=connecting=disconnecting=false for
    // that window made the UI show "Off" while the tunnel was still up, let
    // toggle() start a connect that raced the pending one, and let removeConfig()
    // miss its delete-active guard (leaving m_pendingReconnect to auto-connect a
    // config the user never selected).
    const bool switching = m_reapplying
            && (st == VpnHelperClient::State::Disconnecting
                || st == VpnHelperClient::State::Disconnected);
    m_connecting = st == VpnHelperClient::State::Connecting
                   || st == VpnHelperClient::State::Reconnecting
                   || st == VpnHelperClient::State::WaitingForNetwork
                   || switching || m_endpointAckPending || m_awaitingToml;
    m_disconnecting = st == VpnHelperClient::State::Disconnecting && !m_reapplying;
}

void Backend::onVpnClientStateChanged(VpnHelperClient::State st)
{
    const bool wasConnected = m_connected;
    applyVpnClientState(st);
    emit stateChanged();
    appendLog(QStringLiteral("INFO"), statusText());
    if (m_connected && !wasConnected)
        checkSystemDnsAfterConnect();
    // A config switch / live rule reapply disconnects first, then reconnects only
    // once the old tunnel is fully down. Defer so we never re-enter the VPN client
    // from inside its own state callback (disconnectVpn can emit this synchronously).
    if (st == VpnHelperClient::State::Disconnected && m_pendingReconnect)
        QTimer::singleShot(0, this, [this]() { firePendingReconnect(); });
    // A subscription's update to the active config waits while the tunnel is
    // coming up or going down, and applies once it is not; and a tunnel that came
    // up from the config before a refresh wrote it is rebuilt with it.
    if (!m_connecting && !m_disconnecting)
        flushHeldSubscriptionUpdates();
}

bool Backend::isInternalVpnError(const QString &m) const
{
    const QString lower = m.toLower();
    return lower.contains(QLatin1String("recovery:"))
           || lower.contains(QLatin1String("fd watchdog:"))
           || lower.contains(QLatin1String("network wait timeout:"));
}

namespace {

// The core's words for a server that turned the username and password away
// contain "auth" or "credential". So do its words about the client random auth
// key (core 1.3: "Failed to derive client_random from auth key", when the
// handshake has no server name to bind the key to), and telling the user to
// check their password for that would send them the wrong way. Those words
// reach the core's log, not the state event FreeTunnel reports from: an upstream
// that cannot open its session says "Failed to open session with endpoint"
// whatever the reason was. So this is a guard against a core that does say it,
// not a reading of what 1.3 sends.
bool sayCredentialsWereRefused(const QString &lower)
{
    if (lower.contains(QLatin1String("auth key")) || lower.contains(QLatin1String("auth_key"))
        || lower.contains(QLatin1String("client_random"))) {
        return false;
    }
    return lower.contains(QLatin1String("auth")) || lower.contains(QLatin1String("credential"));
}

QString classifyVpnErrorMessage(const QString &lower)
{
    // Helper lifecycle messages are already written for humans — and phrases
    // like "authorization may have been declined" would false-match the
    // credential branch below and turn an elevation refusal into a bogus
    // "Authentication failed — check the username and password".
    if (lower.contains(QLatin1String("helper")))
        return QString();
    if (lower.contains(QLatin1String("disconnect")) || lower.contains(QLatin1String("core"))) {
        return QCoreApplication::translate(
                "Backend",
                "Connection lost — couldn't reach the server. Check the config or your network.");
    }
    if (lower.contains(QLatin1String("timeout")) || lower.contains(QLatin1String("timed out"))) {
        return QCoreApplication::translate("Backend", "Server isn't responding (timed out).");
    }
    if (sayCredentialsWereRefused(lower)) {
        return QCoreApplication::translate("Backend",
                                           "Authentication failed — check the username and password.");
    }
    return QString();
}

// "Connection failed: X" is the core saying the session never came up; X is its
// own wording plus the error code. The two reasons a user can act on are said in
// their language; anything else keeps X, code and all, because that is what
// tells a support thread what went wrong, under a translated lead-in.
QString friendlyConnectFailure(const QString &reason)
{
    const QString lower = reason.toLower();
    if (sayCredentialsWereRefused(lower)) {
        return QCoreApplication::translate("Backend",
                                           "Authentication failed — check the username and password.");
    }
    if (lower.contains(QLatin1String("timeout")) || lower.contains(QLatin1String("timed out")))
        return QCoreApplication::translate("Backend", "Server isn't responding (timed out).");
    return QCoreApplication::translate("Backend", "Couldn't connect to the server: %1").arg(reason);
}

// Worded by the helper with a value filled in, so matched by what surrounds the
// value. Marked here as well, so they stay in the catalogue whatever the helper
// code does.
struct HelperTemplate {
    const char *context;
    const char *text;
};
const HelperTemplate kHelperTemplates[] = {
        {"QObject", QT_TRANSLATE_NOOP("QObject", "wintun.dll is missing next to FreeTunnel.exe (%1). "
                                                 "Reinstall from the official installer.")},
        {"QtTrustTunnelClient", QT_TRANSLATE_NOOP("QtTrustTunnelClient", "Failed parsing config: %1")},
        {"QtTrustTunnelClient",
         QT_TRANSLATE_NOOP("QtTrustTunnelClient", "%1 (likely needs sudo/admin privileges)")},
};

// The helper words some messages itself, and it runs elevated without the
// user's language, so they arrive in English. This catalogue has them. Empty
// when @p m is not one of them.
QString translatedHelperWords(const QString &m)
{
    const QByteArray source = m.toUtf8();
    for (const char *context : {"QObject", "QtTrustTunnelClient"}) {
        const QString local = QCoreApplication::translate(context, source.constData());
        if (local != m)
            return local;
    }
    for (const HelperTemplate &t : kHelperTemplates) {
        const QString text = QString::fromUtf8(t.text);
        const qsizetype at = text.indexOf(QLatin1String("%1"));
        const QString before = text.left(at);
        const QString after = text.mid(at + 2);
        if (m.size() <= before.size() + after.size() || !m.startsWith(before) || !m.endsWith(after))
            continue;
        const QString local = QCoreApplication::translate(t.context, t.text);
        if (local != text)
            return local.arg(m.mid(before.size(), m.size() - before.size() - after.size()));
    }
    return QString();
}

} // namespace

QString Backend::friendlyVpnError(const QString &m) const
{
    const QString helperWords = translatedHelperWords(m);
    if (!helperWords.isEmpty())
        return helperWords;
    // Windows with no network: the core finds no adapter to read the DNS servers
    // off (set_system_dns(), see dnsFailureOutcome in qt_trusttunnel_uplink.cpp),
    // and the attempt is tried again until there is one. Its own words name an
    // interface and a function, in English, every time it is tried.
    if (m.contains(QLatin1String("Couldn't detect active network interface")))
        return tr("No network connection. FreeTunnel will connect as soon as there is one.");
    static const QLatin1String failedPrefix("Connection failed:");
    if (m.startsWith(failedPrefix, Qt::CaseInsensitive))
        return friendlyConnectFailure(m.mid(failedPrefix.size()).trimmed());
    const QString classified = classifyVpnErrorMessage(m.toLower());
    return classified.isEmpty() ? m : classified;
}

void Backend::emitDedupedVpnError(const QString &friendly)
{
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (friendly == m_lastErrorMsg && now - m_lastErrorAt <= 30000)
        return;
    m_lastErrorMsg = friendly;
    m_lastErrorAt = now;
    emit errorOccurred(friendly);
}

void Backend::onVpnErrorReceived(const QString &m)
{
    appendLog(QStringLiteral("ERROR"), m);
    // NOT gated on m_inConnect: a synchronous helper-spawn failure (no
    // pkexec/sudo, token file not writable) emits from inside connectVpn(),
    // and swallowing it left Connect looking like a silent no-op. The old
    // session's chatter during a switch is dropped by m_reapplying, repeats by
    // the 30 s dedupe below.
    if (m_reapplying || isInternalVpnError(m))
        return;
    settleRefusedConnect();
    emitDedupedVpnError(friendlyVpnError(m));
}

// A connect refused outright reports an error and no state: the core already in
// Error and handed a config it cannot load, a missing wintun.dll, a helper
// without privileges. Nothing else would take the UI off the optimistic
// "Connecting…" connectVpn() set, so it pulsed until the user clicked to cancel,
// and the Connect hotkey and links were ignored meanwhile.
void Backend::settleRefusedConnect()
{
    if (!m_connecting || m_awaitingToml)
        return;
    const VpnHelperClient::State st = m_client.state();
    if (st != VpnHelperClient::State::Disconnected && st != VpnHelperClient::State::Error)
        return;
    m_connecting = false;
    m_endpointAckPending = false;
    emit stateChanged();
}

void Backend::onStatsTick()
{
    m_downRate = static_cast<double>(m_accDown);
    m_upRate = static_cast<double>(m_accUp);
    m_accUp = m_accDown = 0;
    // The graph is empty while Off and starts afresh with each session.
    if (m_connected) {
        m_speedHistory.add(m_downRate, m_upRate);
        m_peakDown = qMax(m_peakDown, m_downRate);
        m_peakUp = qMax(m_peakUp, m_upRate);
    } else
        m_speedHistory.clear();
    emit tick();
}

QString Backend::statusText() const {
    if (m_endpointAckPending || (m_awaitingToml && m_connecting))
        return tr("Connecting…");
    switch (m_client.state()) {
    case VpnHelperClient::State::Connected: return tr("Connected");
    case VpnHelperClient::State::Connecting: return tr("Connecting…");
    case VpnHelperClient::State::Reconnecting: return tr("Reconnecting…");
    case VpnHelperClient::State::WaitingForNetwork: return tr("Waiting for network…");
    case VpnHelperClient::State::Disconnecting: return tr("Disconnecting…");
    case VpnHelperClient::State::Error: return tr("Error");
    default: return tr("Off");
    }
}

QString Backend::sessionTime() const {
    if (!m_connected)
        return QString();
    qint64 secs = m_session.elapsed() / 1000;
    return QStringLiteral("%1:%2:%3")
            .arg(secs / 3600, 2, 10, QChar('0'))
            .arg((secs % 3600) / 60, 2, 10, QChar('0'))
            .arg(secs % 60, 2, 10, QChar('0'));
}

static QString fmtRate(double bytesPerSec) {
    return QString::number(bytesPerSec / 1.0e6, 'f', 1);
}
QVariantMap Backend::lastSession() const
{
    if (m_lastSession.duration.isEmpty()) return {};
    return {{"duration", m_lastSession.duration}, {"down", m_lastSession.down}, {"up", m_lastSession.up}};
}

QString Backend::peakDown() const { return fmtRate(m_peakDown); }
QString Backend::peakUp() const { return fmtRate(m_peakUp); }
QString Backend::downSpeed() const { return fmtRate(m_downRate); }
QString Backend::upSpeed() const { return fmtRate(m_upRate); }
QVariantList Backend::downHistory() const {
    QVariantList out;
    for (int i = 0; i < m_speedHistory.size(); ++i)
        out << m_speedHistory.down(i);
    return out;
}
QVariantList Backend::upHistory() const {
    QVariantList out;
    for (int i = 0; i < m_speedHistory.size(); ++i)
        out << m_speedHistory.up(i);
    return out;
}

QString Backend::activeConfig() const {
    return m_activePath.isEmpty() ? tr("No config") : nameForPath(m_activePath);
}

QString Backend::nameForPath(const QString &path) const {
    return QFileInfo(path).completeBaseName();
}

void Backend::reloadConfigs() {
    m_paths = loadStoredConfigs();
    m_names.clear();
    for (const QString &p : m_paths)
        m_names << nameForPath(p);
    ++m_pingGeneration; // invalidate in-flight probes: indices are shifting
    m_pings.clear(); // indices shifted — stale pings would mislabel servers
    emit pingsChanged();
    emit configsChanged();
}

// toggle / shouldSkipConnectAttempt / logConnectAttempt / failConnectWithoutSecrets /
// connectVpn / startConnectAttempt / buildConnectTomlAsync / onConnectTomlReady /
// disconnectVpn live in BackendConnect.cpp.

void Backend::prepareQuit() {
    if (m_shutdownPrepared)
        return;
    m_shutdownPrepared = true;
    if (!m_quitting) {
        m_quitting = true;
        emit aboutToShutdown();
    }
    unregisterHotkeys();
    m_ticker.stop();
    m_client.shutdown();
    freetunnel::sweepStaleMaterializedConfigs();
}

bool Backend::applicationClosingDown() const
{
    return m_quitting || QCoreApplication::closingDown();
}

void Backend::quitApplication() {
    if (m_quitting)
        return;
    m_quitting = true;
    emit aboutToShutdown();
    // Let QML hide the tray icon before exit (macOS keeps running while status items exist).
    QMetaObject::invokeMethod(qApp, []() { QCoreApplication::exit(0); }, Qt::QueuedConnection);
}

QString Backend::credentialStorageWarning() const
{
    // Answered once per process, because answering can take seconds: on Linux
    // the probe asks the session bus for a keyring, which may start one, behind
    // a nested event loop on the GUI thread, and the Settings page reads this
    // property from three separate bindings — so every visit to that page
    // stalled the interface three times over for an answer that had not changed.
    //
    // The answer is kept, not the sentence, which is put into words on each read
    // in the language then in force. It is first read while the window loads,
    // before any translator is in, so a kept sentence was English in a Russian
    // window for the whole session.
    if (!m_credentialStoreMissing.has_value()) {
#if defined(Q_OS_LINUX) && !defined(Q_OS_ANDROID)
        m_credentialStoreMissing = !freetunnel::CredentialStore::secureStorageAvailable();
#else
        m_credentialStoreMissing = false;
#endif
    }
    if (!*m_credentialStoreMissing)
        return QString();
    // No secret-tool: release builds reach the keyring through libsecret.
    return tr("Secure credential storage is unavailable. Install gnome-keyring or "
              "KWallet before saving VPN passwords.");
}

void Backend::recheckCredentialStorage()
{
    // The declared NOTIFY signal had no sender anywhere, so a banner shown at
    // startup stayed shown for the life of the process even after the user
    // installed or unlocked a keyring — and, with the cache above, would now stay
    // shown for a second reason. Called from the one place that learns the
    // storage is not working: a save that failed on the password.
    const bool before = m_credentialStoreMissing.value_or(false);
    m_credentialStoreMissing.reset();
    credentialStorageWarning(); // asks again
    if (m_credentialStoreMissing.value_or(false) != before)
        emit credentialStorageChanged();
}

// The moment the app learns the credential store is not working, from a save or
// an import alike. Ask again first, so that the Settings banner matches what just
// happened rather than what was true at startup, and so that the message can use
// the answer: on Linux it asks the session bus for a Secret Service
// (secretServiceOnSessionBus), and one that is there and refused was locked.
void Backend::reportPasswordNotStored()
{
    recheckCredentialStorage();
    emit errorOccurred(freetunnel::backend_config::passwordNotStoredMessage(
            !m_credentialStoreMissing.value_or(false)));
}

// A secret the credential store could not be asked for: a connect, the editor, a
// link or an export has stopped for want of it. Asked again first, as above, so
// that the wording and the banner match what the store is now. The line in the log
// is the message the user is shown, since the detail (an OSStatus, a Win32 code, a
// GError) is the credential store's own, and logged there.
QString Backend::noteSecretNotRead(freetunnel::SecretUnreadable which)
{
    recheckCredentialStorage();
    const QString message = which == freetunnel::SecretUnreadable::AuthKey
            ? freetunnel::backend_config::authKeyNotReadMessage()
            : freetunnel::backend_config::passwordNotReadMessage(!m_credentialStoreMissing.value_or(false));
    appendLog(QStringLiteral("WARN"), message);
    return message;
}

void Backend::reportSecretNotRead(freetunnel::SecretUnreadable which)
{
    emit errorOccurred(noteSecretNotRead(which));
}

void Backend::retranslate()
{
    // Called once a new translator is in (AppGuiMain). QML's qsTr bindings follow
    // by themselves; these are words Backend put together earlier and kept, which
    // stayed in the language they were made in.
    if (m_credentialStoreMissing.value_or(false))
        emit credentialStorageChanged();
    if (m_updateWords) {
        m_updateMessage = m_updateWords();
        emit updateChanged();
    }
    // Ping times are "<n> ms" with a translated unit; the number stays.
    bool pingsMoved = false;
    for (QVariant &ping : m_pings) {
        const QString text = ping.toString();
        qsizetype digits = 0;
        while (digits < text.size() && text.at(digits).isDigit())
            ++digits;
        if (digits == 0)
            continue;
        ping = text.left(digits) + tr(" ms");
        pingsMoved = true;
    }
    if (pingsMoved)
        emit pingsChanged();
}

// Any web page can open a link, so a link that would take the tunnel down, or
// keep "Connect on startup" from bringing it up, is asked about first. A command
// someone runs, from a script or a Stream Deck button, is theirs and acts at
// once, as the hotkeys do. Connecting is never asked about.
bool Backend::linkWouldTurnVpnOff(const freetunnel::ControlCommand &cmd) const
{
    using freetunnel::ControlAction;
    if (!cmd.fromLink)
        return false;
    const bool up = m_connected || m_connecting;
    if (cmd.action == ControlAction::Toggle)
        return up;
    return cmd.action == ControlAction::Disconnect
            && (up || m_client.sessionActive() || m_autoConnectTimer.isActive());
}

bool Backend::handleControl(const QString &command) {
    using freetunnel::ControlAction;
    const auto cmd = freetunnel::parseControlCommand(command);
    if (linkWouldTurnVpnOff(cmd)) {
        emit deepLinkDisconnectConfirmationRequired();
        return true;
    }
    switch (cmd.action) {
    case ControlAction::ImportLink: importDeepLink(cmd.payload); break;
    case ControlAction::Toggle:     toggle(); break;
    case ControlAction::Connect:    connectVpn(); break;
    case ControlAction::Disconnect: disconnectVpn(); break;
    case ControlAction::None:       break; // window raise handled by the caller
    }
    return false;
}

void Backend::selectConfig(int index) {
    if (index < 0 || index >= m_paths.size())
        return;
    if (m_paths.at(index) == m_activePath) // already active — don't reconnect
        return;
    m_activePath = m_paths.at(index);
    m_settings.last_config_path = m_activePath;
    persistSettings();
    emit configChanged();
    // And splitChanged, because which config is active decides which profile the
    // tunnel uses, and therefore whether "Through VPN" has any rules at all. The
    // Split page's standing warning is bound to that and read nothing here, so it
    // kept describing the config before this one. removeProfile() emits both for
    // the same reason.
    emit splitChanged();
    // An update held for the config the tunnel was coming up from need not wait
    // for the tunnel any more.
    flushHeldSubscriptionUpdates();
    if (m_connected || m_connecting || m_client.sessionActive())
        reconnectActiveConfig(true);
}

void Backend::removeConfig(int index) {
    if (index < 0 || index >= m_paths.size())
        return;
    const QString path = m_paths.at(index);
    // Deleting the config we're actively connected to (or connecting to) must
    // tear the tunnel down. Otherwise the helper keeps an orphaned tunnel to a
    // server that no longer has a config, and the active slot silently shifts to
    // whatever config lands first below — leaving m_connected true, so its
    // "connected" badge would jump onto a config that isn't actually up.
    if ((path == m_activePath || path == m_sessionConfigPath)
        && (m_connected || m_connecting || m_client.sessionActive()))
        disconnectVpn();
    freetunnel::CredentialStore::deletePassword(freetunnel::CredentialStore::keyForConfigPath(path));
    freetunnel::CredentialStore::deletePassword(freetunnel::CredentialStore::keyForConfigAuthKey(path));
    forgetSubscription(path); // and its subscription's address, which also holds the password
    // Remove the TOML itself when we own it (imported/created configs live in
    // the app config dir) — a "deleted" server shouldn't stay recoverable on
    // disk with its hostname/username/cert. Files elsewhere are the user's.
    const QString appConfigDir = QFileInfo(
            QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation)).absoluteFilePath();
    if (QFileInfo(path).absolutePath() == appConfigDir)
        QFile::remove(path);
    QStringList stored = loadStoredConfigs();
    stored.removeAll(path);
    saveStoredConfigs(stored);
    if (m_settings.config_profiles.remove(path) > 0)
        persistSettings();
    if (m_activePath == path)
        m_activePath.clear();
    reloadConfigs();
    if (m_activePath.isEmpty() && !m_paths.isEmpty())
        m_activePath = m_paths.first();
    // Save the fallback as the one to start with. Left pointing at the deleted
    // file, the next launch fell back to whatever row was first by then, which
    // after an import or a reorder is a config nobody picked, and "Connect on
    // startup" connected to it.
    if (m_settings.last_config_path != m_activePath) {
        m_settings.last_config_path = m_activePath;
        persistSettings();
    }
    emit configChanged();
    // The config that took over may use another split profile, and the Split
    // page's notice kept describing the deleted one. See selectConfig().
    emit splitChanged();
}
