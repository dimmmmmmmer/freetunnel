// cppcheck-suppress-file missingIncludeSystem
#include "vpn/vpn_helper_client.h"
#include "vpn/vpn_helper_launch.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileDevice>
#include <QFileInfo>
#include <QHostAddress>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QRandomGenerator>
#include <QStandardPaths>
#include <QTcpSocket>
#include <QTemporaryFile>
#include <QTimer>
#include <utility>

#if defined(Q_OS_UNIX)
#include <sys/stat.h>
#include <unistd.h>
#endif

#include "vpn/vpn_helper_protocol.h"

namespace {

const QHostAddress kLoopback = QHostAddress(QStringLiteral("127.0.0.1"));

// How long the peer on the helper port has to answer the hello. The real helper
// replies out of its newConnection handler, so this is orders of magnitude more
// than it needs; it is sized to be unmistakably a failure rather than a slow
// machine.
constexpr int kHandshakeDeadlineMs = 15000;

// The token file, in this user's own config directory. The helper accepts only a
// file named this way (readHelperTokenFile).
const QLatin1String kTokenFilePattern(".fthelper-*");

QString tokenFileDir()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
}

// A token file this old belongs to no attempt: the GUI gives the helper a minute
// to answer and then removes its file itself, and the helper quits on its own
// one-minute deadline.
constexpr qint64 kStaleTokenFileSecs = 5 * 60;

// Only a regular file of this user's, not a link, last changed before @p cutoff.
// From lstat on POSIX, so a link is judged as itself; QFile::remove() unlinks the
// name and never follows a link that took its place in between.
bool isStaleTokenFileOfOurs(const QString &path, const QDateTime &cutoff)
{
#if defined(Q_OS_UNIX)
    struct stat st = {};
    if (::lstat(QFile::encodeName(path).constData(), &st) != 0)
        return false;
    return S_ISREG(st.st_mode) && st.st_uid == ::geteuid()
            && st.st_mtime < cutoff.toSecsSinceEpoch();
#else
    // The folder is under the user's own profile, which other accounts cannot
    // write to; Qt reports no owner on Windows without an NTFS lookup.
    const QFileInfo fi(path);
    return fi.isFile() && !fi.isSymLink() && fi.lastModified() < cutoff;
#endif
}

} // namespace

VpnHelperClient::VpnHelperClient(QObject *parent) : QObject(parent)
{
    removeStaleTokenFiles(tokenFileDir(), kStaleTokenFileSecs);
}

int VpnHelperClient::removeStaleTokenFiles(const QString &dir, qint64 minAgeSecs)
{
    const QDateTime cutoff = QDateTime::currentDateTimeUtc().addSecs(-minAgeSecs);
    const QDir d(dir);
    int removed = 0;
    // Every kind of entry, so that a link or a folder with the name is seen and
    // turned away here rather than left out of the listing by Qt's own rules.
    const QStringList names = d.entryList({kTokenFilePattern},
                                          QDir::AllEntries | QDir::Hidden | QDir::System
                                                  | QDir::NoDotAndDotDot);
    for (const QString &name : names) {
        const QString path = d.filePath(name);
        if (isStaleTokenFileOfOurs(path, cutoff) && QFile::remove(path))
            ++removed;
    }
    return removed;
}

VpnHelperClient::~VpnHelperClient() {
    shutdown();
}

void VpnHelperClient::shutdown() {
    if (m_sock && m_helloAcked) {
        QJsonObject q;
        q["cmd"] = "quit";
        send(q);
        m_sock->flush();
        m_sock->waitForBytesWritten(300);
    }
    abortStartup();
}

void VpnHelperClient::clearTokenFile() {
    if (m_tokenPath.isEmpty())
        return;
    QFile::remove(m_tokenPath);
    m_tokenPath.clear();
}

static VpnHelperClient::State stateFromString(const QString &s) {
    using S = VpnHelperClient::State;
    if (s == "Connecting") return S::Connecting;
    if (s == "Connected") return S::Connected;
    if (s == "Reconnecting") return S::Reconnecting;
    if (s == "WaitingForNetwork") return S::WaitingForNetwork;
    if (s == "Disconnecting") return S::Disconnecting;
    if (s == "Error") return S::Error;
    return S::Disconnected;
}

bool VpnHelperClient::loadConfigFromToml(const QString &toml) {
    m_configToml = toml;
    m_stageRoutingForConnect = true;
    return !toml.isEmpty();
}

void VpnHelperClient::setExtraExclusions(const std::vector<std::string> &exclusions) {
    m_exclusions = exclusions;
    if (m_helloAcked) {
        QJsonObject c; c["cmd"] = "setExclusions";
        QJsonArray arr;
        for (const auto &d : m_exclusions) arr.append(QString::fromStdString(d));
        c["domains"] = arr;
        send(c);
    }
}

void VpnHelperClient::setExcludedRoutes(const std::vector<std::string> &routes) {
    m_excludedRoutes = routes;
    if (m_helloAcked) {
        QJsonObject c; c["cmd"] = "setRoutes";
        QJsonArray arr;
        for (const auto &r : m_excludedRoutes) arr.append(QString::fromStdString(r));
        c["excluded"] = arr;
        send(c);
    }
}

void VpnHelperClient::setAppRules(const std::vector<std::string> &rules) {
    m_appRules = rules;
    if (m_helloAcked) {
        QJsonObject c; c["cmd"] = "setAppRules";
        QJsonArray arr;
        for (const auto &r : m_appRules) arr.append(QString::fromStdString(r));
        c["rules"] = arr;
        send(c);
    }
}

void VpnHelperClient::setSplitRouting(std::vector<std::string> exclusions, bool selective,
                                      std::vector<std::string> appRules) {
    m_exclusions = std::move(exclusions);
    m_selective = selective;
    m_appRules = std::move(appRules);
    if (!m_helloAcked || m_stageRoutingForConnect)
        return; // handleReadyEvent() sends them all
    QJsonArray domains;
    for (const auto &d : m_exclusions) domains.append(QString::fromStdString(d));
    QJsonArray apps;
    for (const auto &r : m_appRules) apps.append(QString::fromStdString(r));
    QJsonObject c;
    c["cmd"] = "setSplitRouting";
    c["domains"] = domains;
    c["selective"] = selective;
    c["rules"] = apps;
    send(c);
}

void VpnHelperClient::setVpnMode(bool selective) {
    m_selective = selective;
    if (m_helloAcked) {
        QJsonObject c; c["cmd"] = "setMode"; c["selective"] = selective;
        send(c);
    }
}

void VpnHelperClient::setPrivacyRouting(bool dns, bool stun)
{
    m_dnsThroughVpn = dns;
    m_stunThroughVpn = stun;
    if (m_helloAcked)
        send({{"cmd", "setPrivacyRouting"}, {"dns", dns}, {"stun", stun}});
}

void VpnHelperClient::setKillSwitch(bool enabled) {
    m_killSwitch = enabled;
    if (m_helloAcked) {
        QJsonObject c; c["cmd"] = "setKillSwitch"; c["enabled"] = enabled;
        send(c);
    }
}

void VpnHelperClient::setKillSwitchPortsFromConfig(bool enabled) {
    m_killSwitchPortsFromConfig = enabled;
    if (m_helloAcked) {
        QJsonObject c; c["cmd"] = "setKillSwitchPortsFromConfig"; c["enabled"] = enabled;
        send(c);
    }
}

void VpnHelperClient::setLogLevel(const QString &level) {
    m_logLevel = level;
    if (m_helloAcked) {
        QJsonObject c; c["cmd"] = "setLogLevel"; c["level"] = level;
        send(c);
    }
}

void VpnHelperClient::setSessionLogging(bool enabled)
{
    m_loggingEnabled = enabled;
}

void VpnHelperClient::connectVpn() {
    m_stageRoutingForConnect = false;
    if (!ensureHelper())
        return;
    if (!m_helloAcked) {
        m_connectPending = true;
        return;
    }
    QJsonObject c;
    c["cmd"] = "connect";
    c["loggingEnabled"] = m_loggingEnabled;
    c["configToml"] = m_configToml; // inline only — the helper refuses file paths
    c["requestId"] = QString::number(++m_endpointRequestId);
    m_requestedConfigToml = m_configToml;
    QJsonArray domains;
    for (const auto &domain : m_exclusions) domains.append(QString::fromStdString(domain));
    QJsonArray apps;
    for (const auto &app : m_appRules) apps.append(QString::fromStdString(app));
    c["domains"] = domains;
    c["selective"] = m_selective;
    c["rules"] = apps;
    c["stagedRouting"] = true;
    send(c);
    // Keep the accepted session separately: preparing a replacement may fail.
    // Until acknowledged this snapshot describes only the requested session.
    m_sessionBuiltWith = sessionSettings();
}

VpnHelperClient::SessionSettings VpnHelperClient::sessionSettings() const {
    return {m_excludedRoutes, m_killSwitch, m_killSwitchPortsFromConfig};
}

bool VpnHelperClient::sessionSettingsChanged() const {
    return !m_sessionBuiltWith || *m_sessionBuiltWith != sessionSettings();
}

void VpnHelperClient::disconnectVpn() {
    ++m_endpointRequestId;
    m_stageRoutingForConnect = false;
    m_sessionConfigToml.clear();
    m_requestedConfigToml.clear();
    if (!m_helloAcked) {
        abortStartup();
        // Cancelling during helper startup/elevation: the state is still
        // Disconnected (nothing sets Connecting locally — states arrive from the
        // helper), so a value-guarded setState emitted nothing at all. The GUI
        // clears its "disconnecting" flag only from this signal, so it stuck on
        // "Disconnecting…" forever and every later connect became a silent
        // no-op. Always report the outcome, even when the value is unchanged.
        m_state = State::Disconnected;
        emit stateChanged(m_state);
        return;
    }
    if (!m_sock) return;
    QJsonObject c; c["cmd"] = "disconnect"; send(c);
    m_liveSession = false;
    m_committedSessionSettings.reset();
    m_sessionConfigToml.clear();
    m_sessionBuiltWith.reset();
}

void VpnHelperClient::abortStartup() {
    m_connectPending = false;
    m_liveSession = false;
    m_committedSessionSettings.reset();
    m_sessionConfigToml.clear();
    m_sessionBuiltWith.reset(); // a helper going away takes its session with it
    m_starting = false;
    m_helloAcked = false;
    m_peerProven = false;
    m_guiNonce.clear();
    // A partial line left over from the dead connection would otherwise be
    // prepended to the next helper's first message and swallow its challenge.
    m_buf.clear();
    if (m_attempt) { m_attempt->stop(); m_attempt->deleteLater(); m_attempt = nullptr; }
    if (m_handshake) { m_handshake->stop(); m_handshake->deleteLater(); m_handshake = nullptr; }
    if (m_sock) { m_sock->abort(); m_sock->deleteLater(); m_sock = nullptr; }
    // On macOS m_proc is osascript, not the helper — the helper was exec'd into
    // the background and survives this kill. Two things bound it: deleting the
    // token file below makes a helper that has not read it yet exit immediately
    // (no token, no start), and one that already read it finds itself
    // unauthenticated and self-quits on its own 60 s deadline. Until then it
    // holds a loopback port with a token nobody will ever present, so it cannot
    // be driven — but it is a live root process, which is why the deadline
    // exists at all.
    if (m_proc) { m_proc->kill(); m_proc->deleteLater(); m_proc = nullptr; }
    clearTokenFile();
}

void VpnHelperClient::resetHelperTransport()
{
    m_buf.clear();
    m_viaService = false;
    m_preparingInstalledHelper = false;
    if (m_sock) {
        m_sock->deleteLater();
        m_sock = nullptr;
    }
    if (m_proc) {
        m_proc->deleteLater();
        m_proc = nullptr;
    }
}

bool VpnHelperClient::configureProductionHelper()
{
#if defined(Q_OS_WIN)
    // The helper is this same executable and refuses to start without wintun.dll
    // beside it. It says so only inside its own hidden, elevated process, whose
    // exit nothing here can see, so the GUI used to poll for a minute and then
    // blame the elevation. Same folder, same file: look before asking for it.
    // QObject::tr and the helper's wording, so the one translation serves both.
    const QString appDir = QCoreApplication::applicationDirPath();
    if (!QFile::exists(appDir + QStringLiteral("/wintun.dll"))) {
        fail(QObject::tr("wintun.dll is missing next to FreeTunnel.exe (%1). "
                         "Reinstall from the official installer.")
                     .arg(appDir));
        return false;
    }
#endif
    // Full dynamic/ephemeral port range 49152–65535 (16384 ports).
    m_tcpPort = static_cast<quint16>(49152 + QRandomGenerator::system()->bounded(16384));
    // Two 64-bit CSPRNG values, zero-padded to a fixed 32-hex (128-bit) string —
    // QString::number(…, 16) drops leading zero nibbles, which would otherwise
    // make the token length leak a little and vary between runs.
    m_token = QStringLiteral("%1%2")
                      .arg(QRandomGenerator::system()->generate64(), 16, 16, QLatin1Char('0'))
                      .arg(QRandomGenerator::system()->generate64(), 16, 16, QLatin1Char('0'));
    clearTokenFile();
    const QString dir = tokenFileDir();
    QDir().mkpath(dir);
    QTemporaryFile tf(dir + QStringLiteral("/.fthelper-XXXXXX"));
    tf.setAutoRemove(false);
    if (!tf.open()) {
        fail(tr("Could not create the VPN helper token file"));
        return false;
    }
    tf.write(m_token.toUtf8());
    tf.close();
    QFile::setPermissions(tf.fileName(), QFileDevice::ReadOwner | QFileDevice::WriteOwner);
    m_tokenPath = tf.fileName();

    QString err;
    if (!spawnElevatedHelper(m_tcpPort, m_tokenPath, &err)) {
        fail(err.isEmpty() ? tr("Could not start the VPN helper") : err);
        return false;
    }
    watchElevationOutcome();
    return true;
}

// spawnElevatedHelper and watchElevationOutcome, with the macOS and Windows
// launchers and the command lines handed to the elevator (linuxHelperCommand,
// startLinuxElevation, macHelperElevationScript, windowsHelperParameters), live
// in vpn_helper_elevation.cpp.

bool VpnHelperClient::configureTestHelper()
{
#ifdef FT_ENABLE_TEST_HOOKS
    m_tcpPort = static_cast<quint16>(qEnvironmentVariableIntValue("FT_TEST_HELPER_PORT"));
    m_token = QString::fromUtf8(qgetenv("FT_TEST_HELPER_TOKEN"));
    if (m_token.isEmpty()) {
        fail(tr("FT_TEST_HELPER_TOKEN is required when FT_TEST_HELPER_PORT is set"));
        return false;
    }
    return true;
#else
    return false;
#endif
}

void VpnHelperClient::wireHelperSocket(bool testHelper)
{
    m_sock = new QTcpSocket(this);
    connect(m_sock, &QTcpSocket::connected, this, &VpnHelperClient::onSocketConnected);
    connect(m_sock, &QTcpSocket::readyRead, this, &VpnHelperClient::onReadyRead);
    connect(m_sock, &QTcpSocket::disconnected, this, [this]() {
        m_helloAcked = false;
        m_peerProven = false;
        m_starting = false;
        ++m_endpointRequestId;
        m_stageRoutingForConnect = false;
        m_requestedConfigToml.clear();
        m_liveSession = false;
        m_committedSessionSettings.reset();
        m_sessionConfigToml.clear();
        m_sessionBuiltWith.reset(); // the helper took its session with it
        if (m_state != State::Disconnected)
            setState(State::Disconnected);
    });
    if (testHelper) {
        m_sock->connectToHost(kLoopback, m_tcpPort);
        return;
    }
    startHelperConnectRetry();
}

void VpnHelperClient::startHelperConnectRetry()
{
    if (m_attempt) {
        m_attempt->stop();
        m_attempt->deleteLater();
    }
    m_attempt = new QTimer(this);
    m_tries = 0;
    const auto tryConnect = [this] {
        // The bundled installer has not launched the helper until it reports
        // "starting". Only its preparation deadline applies before that point.
        if (m_preparingInstalledHelper)
            return;
        m_sock->abort();
        m_sock->connectToHost(kLoopback, m_tcpPort);
    };
    connect(m_attempt, &QTimer::timeout, this, [this, tryConnect]() {
        if (!m_sock) {
            if (m_attempt) {
                m_attempt->stop();
                m_attempt->deleteLater();
                m_attempt = nullptr;
            }
            return;
        }
        if (m_sock->state() == QAbstractSocket::ConnectedState) {
            m_attempt->stop();
            m_attempt->deleteLater();
            m_attempt = nullptr;
            return;
        }
        // Started through the Windows helper service, which then stopped again:
        // nothing is coming to this port, so say so now rather than in a minute.
        QString stoppedWhy;
        if (helperServiceStoppedEarly(&stoppedWhy)) {
            m_attempt->stop();
            m_attempt->deleteLater();
            m_attempt = nullptr;
            fail(tr("The VPN helper didn't start — authorization may have been declined, "
                    "or the elevated helper could not be reached.%1")
                         .arg(stoppedWhy));
            return;
        }
        // 60 s for a normal start or password prompt; allow up to four minutes
        // while the signed bundled runtime is verified and installed. The
        // launcher resets the deadline when it starts the session itself.
        if (++m_tries > (m_preparingInstalledHelper ? 960 : 240)) {
            m_attempt->stop();
            m_attempt->deleteLater();
            m_attempt = nullptr;
            const QString detail = m_sock->errorString();
            fail(tr("The VPN helper didn't start — authorization may have been declined, "
                    "or the elevated helper could not be reached.%1")
                         .arg(detail.isEmpty() ? QString()
                                               : QStringLiteral(" (") + detail + QLatin1Char(')')));
            return;
        }
        tryConnect();
    });
    m_attempt->start(250);
    tryConnect();
}

bool VpnHelperClient::ensureHelper() {
    if (m_sock && m_sock->state() == QAbstractSocket::ConnectedState)
        return true;
    if (m_starting)
        return true;
    m_starting = true;
    resetHelperTransport();

#if defined(FT_ENABLE_TEST_HOOKS)
    if (qEnvironmentVariableIsSet("FT_TEST_HELPER_PORT")) {
        if (!configureTestHelper())
            return false;
        wireHelperSocket(true);
        return true;
    }
#endif
    if (!configureProductionHelper())
        return false;
    wireHelperSocket(false);
    return true;
}

void VpnHelperClient::onSocketConnected() {
    m_starting = false;
    // Open with a nonce and NO secret. The helper only starts listening once the
    // elevation prompt is answered, so until then anything could be holding this
    // port — it has to prove it knows the token before we send it anything.
    m_guiNonce = QStringLiteral("%1%2")
                         .arg(QRandomGenerator::system()->generate64(), 16, 16, QLatin1Char('0'))
                         .arg(QRandomGenerator::system()->generate64(), 16, 16, QLatin1Char('0'));
    QJsonObject hello;
    hello["cmd"] = "hello";
    hello["nonce"] = m_guiNonce;
    send(hello);

    // And a deadline on the answer. The helper writes its challenge straight out
    // of newConnection, so this is generous by a wide margin for the real one and
    // is the only thing watching anything else.
    if (m_handshake) { m_handshake->stop(); m_handshake->deleteLater(); }
    m_handshake = new QTimer(this);
    m_handshake->setSingleShot(true);
    connect(m_handshake, &QTimer::timeout, this, [this]() {
        if (m_helloAcked)
            return;
        fail(tr("The process answering on the helper port never finished the handshake — "
                "something else may be using that port. Try connecting again."));
    });
    int deadlineMs = kHandshakeDeadlineMs;
#ifdef FT_ENABLE_TEST_HOOKS
    // A test cannot wait fifteen seconds to find out that nothing happened.
    if (qEnvironmentVariableIsSet("FT_TEST_HANDSHAKE_MS"))
        deadlineMs = qEnvironmentVariableIntValue("FT_TEST_HANDSHAKE_MS");
#endif
    m_handshake->start(deadlineMs);
}

void VpnHelperClient::send(const QJsonObject &obj) {
    if (!m_sock) return;
    m_sock->write(QJsonDocument(obj).toJson(QJsonDocument::Compact) + '\n');
}

void VpnHelperClient::onReadyRead() {
    m_buf += m_sock->readAll();
    // Drain complete lines FIRST, then judge what is left. The cap used to be
    // applied to the whole accumulated buffer, so a single readAll() carrying a
    // burst of perfectly well-formed events (the core emits one per flow) killed
    // the helper — and because the buffer survived the teardown, every later
    // connect failed instantly, after the user had re-entered their password.
    int nl = -1;
    while ((nl = m_buf.indexOf('\n')) >= 0) {
        const QByteArray line = m_buf.left(nl);
        m_buf.remove(0, nl + 1);
        const auto doc = QJsonDocument::fromJson(line);
        if (doc.isObject()) handleEvent(doc.object());
    }
    // Only an unterminated remainder can be over-long: a real line never is.
    if (m_buf.size() > vpn_helper::kMaxIpcLineBytes) {
        m_buf.clear();
        fail(tr("VPN helper sent too much data"));
    }
}

void VpnHelperClient::handleReadyEvent()
{
    m_helloAcked = true;
    if (m_handshake) { m_handshake->stop(); m_handshake->deleteLater(); m_handshake = nullptr; }
    // The helper has read the token — its challenge proved as much — and leaves
    // the file to us: running elevated, it deletes nothing (readHelperTokenFile).
    clearTokenFile();
    setVpnMode(m_selective);
    setPrivacyRouting(m_dnsThroughVpn, m_stunThroughVpn);
    setKillSwitch(m_killSwitch);
    setKillSwitchPortsFromConfig(m_killSwitchPortsFromConfig);
    setLogLevel(m_logLevel);
    setExtraExclusions(m_exclusions);
    setExcludedRoutes(m_excludedRoutes);
    setAppRules(m_appRules);
    if (!m_connectPending)
        return;
    m_connectPending = false;
    connectVpn();
}

void VpnHelperClient::handleChallengeEvent(const QJsonObject &ev) {
    // Verify the peer before answering: a wrong proof means we are talking to
    // something that squatted the port, not to our elevated helper. Failing
    // closed here is what keeps the config TOML — and the VPN password in it
    // — from ever reaching it.
    if (m_helloAcked || m_guiNonce.isEmpty())
        return;
    if (!vpn_helper::tokensEqual(
                ev.value("proof").toString(),
                vpn_helper::authProof(m_token, QString::fromLatin1(vpn_helper::kHelperRole),
                                      m_guiNonce))) {
        fail(tr("The process answering on the helper port could not prove it is the "
                "FreeTunnel helper — refusing to send the config."));
        return;
    }
    const QString helperNonce = ev.value("nonce").toString();
    if (helperNonce.isEmpty()) {
        fail(tr("VPN helper sent an invalid challenge"));
        return;
    }
    m_peerProven = true;
    QJsonObject auth;
    auth["cmd"] = "auth";
    auth["proof"] = vpn_helper::authProof(m_token, QString::fromLatin1(vpn_helper::kGuiRole),
                                          helperNonce);
    send(auth);
}

void VpnHelperClient::handleEvent(const QJsonObject &ev) {
    const QString type = ev.value("ev").toString();
    if (type == "challenge") {
        handleChallengeEvent(ev);
        return;
    }
    // Until the peer has proven it holds the token, NOTHING else it says means
    // anything. Verifying the challenge but still acting on an unsolicited
    // "ready" would defeat the whole handshake: a squatter could simply skip the
    // challenge, claim to be ready, and be handed the config TOML — password
    // included — and then report a tunnel that does not exist.
    if (!m_peerProven) {
        fail(tr("The process answering on the helper port did not authenticate — "
                "refusing to continue."));
        return;
    }
    if (type == "ready") {
        handleReadyEvent();
        return;
    }
    if (type == "sessionPresence") {
        m_liveSession = ev.value("active").toBool();
        return;
    }
    if (type == "endpointRequest") {
        if (ev.value("requestId").toString().toULongLong() != m_endpointRequestId)
            return;
        const bool accepted = ev.value("accepted").toBool();
        if (accepted) {
            m_sessionConfigToml = m_requestedConfigToml;
            m_committedSessionSettings = m_sessionBuiltWith;
        } else {
            m_configToml = m_sessionConfigToml;
            m_sessionBuiltWith = m_committedSessionSettings;
        }
        emit endpointRequestFinished(accepted);
        return;
    }
    if (type == "state") {
        setState(stateFromString(ev.value("state").toString()));
        return;
    }
    if (type == "stats") {
        emit tunnelStats(static_cast<quint64>(ev.value("up").toDouble()),
                         static_cast<quint64>(ev.value("down").toDouble()));
        return;
    }
    if (type == "info") {
        emit connectionInfo(ev.value("msg").toString());
        return;
    }
    if (type == "progress") {
        emit connectProgress(ev.value("msg").toString());
        return;
    }
    if (type == "log") {
        emit coreLogLine(ev.value("msg").toString());
        return;
    }
    if (type == "error") {
        emit vpnError(ev.value("msg").toString());
    }
}

void VpnHelperClient::setState(State s) {
    if (m_state == s) return;
    m_state = s;
    emit stateChanged(m_state);
}

void VpnHelperClient::fail(const QString &msg) {
    abortStartup();
    emit vpnError(msg);
    setState(State::Error);
    setState(State::Disconnected);
}
