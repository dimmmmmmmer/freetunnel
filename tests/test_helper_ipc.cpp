// cppcheck-suppress-file missingIncludeSystem
#include <QtTest>

#include <QEventLoop>
#include <QHostAddress>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTcpSocket>
#include <QTimer>
#include <QAbstractSocket>

#include "helper_ipc_mock_server.h"
#include "vpn/vpn_helper_protocol.h"

class TestHelperIpc : public QObject {
    Q_OBJECT

private slots:
    void tokensEqualMatches();
    void authSuccess();
    void authRejectsBadToken();
    void rejectsSecondClientAfterAuth();
    void preAuthSquatterDoesNotBlock();
    void oversizedBufferClosesConnection();
    void acceptsFragmentedRoutingAfterAuth();
    void connectDisconnectFlow();
    void pathOnlyConnectIsRefusedAsByTheRealHelper();
    void preAuthCommandsRejected();
};

void TestHelperIpc::tokensEqualMatches()
{
    QVERIFY(vpn_helper::tokensEqual(QStringLiteral("abc"), QStringLiteral("abc")));
    QVERIFY(!vpn_helper::tokensEqual(QStringLiteral("abc"), QStringLiteral("abd")));
    QVERIFY(!vpn_helper::tokensEqual(QStringLiteral("ab"), QStringLiteral("abc")));
}

void TestHelperIpc::authSuccess()
{
    const QString token = QStringLiteral("test-token-42");
    MockHelperServer server(token);
    QVERIFY(server.listen());

    QTcpSocket client;
    client.connectToHost(QHostAddress(QStringLiteral("127.0.0.1")), server.port());
    QVERIFY(client.waitForConnected(3000));
    server.acceptPending();

    QVERIFY(mockHelperHandshake(server, client, token));
    QVERIFY(server.authed());
}

void TestHelperIpc::authRejectsBadToken()
{
    MockHelperServer server(QStringLiteral("correct"));
    QVERIFY(server.listen());

    QTcpSocket client;
    client.connectToHost(QHostAddress(QStringLiteral("127.0.0.1")), server.port());
    QVERIFY(client.waitForConnected(3000));
    server.acceptPending();

    // Wrong token: the proof over our nonce cannot be produced, so the peer
    // never authenticates.
    QJsonObject hello;
    hello["cmd"] = "hello";
    hello["nonce"] = QStringLiteral("nonce-for-the-wrong-token");
    client.write(QJsonDocument(hello).toJson(QJsonDocument::Compact) + '\n');
    client.flush();
    QVERIFY(server.waitForClientData(3000));
    QVERIFY(client.waitForReadyRead(3000));
    const auto ch = QJsonDocument::fromJson(client.readLine()).object();
    QJsonObject wrong;
    wrong["cmd"] = "auth";
    wrong["proof"] = vpn_helper::authProof(QStringLiteral("wrong"),
                                           QString::fromLatin1(vpn_helper::kGuiRole),
                                           ch.value("nonce").toString());
    client.write(QJsonDocument(wrong).toJson(QJsonDocument::Compact) + '\n');
    client.flush();
    QVERIFY(server.waitForClientData(3000));
    QVERIFY(client.waitForDisconnected(3000));
    QVERIFY(!server.authed());
}

// Once a client has authenticated it owns the single slot — a later connection
// is dropped.
void TestHelperIpc::rejectsSecondClientAfterAuth()
{
    const QString token = QStringLiteral("tok");
    MockHelperServer server(token);
    QVERIFY(server.listen());

    QTcpSocket first;
    first.connectToHost(QHostAddress(QStringLiteral("127.0.0.1")), server.port());
    QVERIFY(first.waitForConnected(3000));
    server.acceptPending();
    QVERIFY(mockHelperHandshake(server, first, token));
    QJsonObject hello;
    hello["cmd"] = "noop";
    first.write(QJsonDocument(hello).toJson(QJsonDocument::Compact) + '\n');
    first.flush();
    QVERIFY(server.waitForClientData(3000));
    QVERIFY(server.authed());

    QTcpSocket second;
    second.connectToHost(QHostAddress(QStringLiteral("127.0.0.1")), server.port());
    QVERIFY(second.waitForConnected(3000));
    server.acceptPending();
    QVERIFY(second.waitForDisconnected(2000));

    QCOMPARE(server.connectionCount(), 2);
}

// A local process that opens the loopback port without the token must not be
// able to block the real client from connecting and authenticating afterwards.
void TestHelperIpc::preAuthSquatterDoesNotBlock()
{
    const QString token = QStringLiteral("real-token");
    MockHelperServer server(token);
    QVERIFY(server.listen());

    // Squatter connects first and never sends a valid hello.
    QTcpSocket squatter;
    squatter.connectToHost(QHostAddress(QStringLiteral("127.0.0.1")), server.port());
    QVERIFY(squatter.waitForConnected(3000));
    server.acceptPending();

    // The real client connects; it displaces the idle squatter and can then
    // authenticate normally.
    QTcpSocket client;
    client.connectToHost(QHostAddress(QStringLiteral("127.0.0.1")), server.port());
    QVERIFY(client.waitForConnected(3000));
    server.acceptPending();
    QVERIFY(squatter.waitForDisconnected(2000));

    QVERIFY(mockHelperHandshake(server, client, token));
    QVERIFY(server.authed());
}

void TestHelperIpc::oversizedBufferClosesConnection()
{
    MockHelperServer server(QStringLiteral("tok"));
    QVERIFY(server.listen());

    QTcpSocket client;
    client.connectToHost(QHostAddress(QStringLiteral("127.0.0.1")), server.port());
    QVERIFY(client.waitForConnected(3000));
    server.acceptPending();

    client.write(QByteArray(vpn_helper::kMaxIpcLineBytes + 1, 'A'));
    client.flush();
    QVERIFY(server.waitForClientData(3000));
    for (int i = 0; i < 300; ++i) {
        if (client.state() == QAbstractSocket::UnconnectedState)
            break;
        QTest::qWait(10);
    }
    QCOMPARE(client.state(), QAbstractSocket::UnconnectedState);
}

void TestHelperIpc::acceptsFragmentedRoutingAfterAuth()
{
    const QString token = QStringLiteral("routing-token");
    MockHelperServer server(token);
    QVERIFY(server.listen());
    QTcpSocket client;
    client.connectToHost(QHostAddress::LocalHost, server.port());
    QVERIFY(client.waitForConnected(3000));
    server.acceptPending();
    QVERIFY(mockHelperHandshake(server, client, token));

    QJsonArray domains;
    for (int i = 0; i < 25000; ++i)
        domains.append(QStringLiteral("route%1.example.test").arg(i));
    const QString command = QStringLiteral("setSplitRouting");
    const QJsonObject routing{{"cmd", command}, {"domains", domains}, {"selective", false},
                              {"rules", QJsonArray{}}};
    const QByteArray frame = QJsonDocument(routing).toJson(QJsonDocument::Compact) + '\n';
    const qsizetype first = vpn_helper::kMaxIpcLineBytes + 1;
    QVERIFY(frame.size() > first);
    QVERIFY(frame.size() < vpn_helper::kMaxAuthedIpcLineBytes);
    QCOMPARE(client.write(frame.constData(), first), first);
    // Wait until the helper has consumed the fragment before sending the newline.
    QTRY_VERIFY(server.bufferedCommandBytes() == first || !server.authed());
    QVERIFY2(server.authed(), "the mock dropped a valid authenticated routing update");
    QCOMPARE(server.countFor(command), 0);
    QCOMPARE(client.write(frame.mid(first)), frame.size() - first);
    QTRY_COMPARE(server.countFor(command), 1);
    QVERIFY(server.lastMessageFor(command) == routing);
}

void TestHelperIpc::connectDisconnectFlow()
{
    const QString token = QStringLiteral("flow-token");
    MockHelperServer server(token);
    QVERIFY(server.listen());

    QTcpSocket client;
    client.connectToHost(QHostAddress(QStringLiteral("127.0.0.1")), server.port());
    QVERIFY(client.waitForConnected(3000));
    server.acceptPending();

    QVERIFY(mockHelperHandshake(server, client, token));

    QJsonObject connectCmd;
    connectCmd["cmd"] = "connect";
    // Inline, as the GUI sends it: a path is what the real helper refuses (see
    // pathOnlyConnectIsRefusedAsByTheRealHelper).
    connectCmd["configToml"] = "[endpoint]\nhostname = \"vpn.example\"\n";
    client.write(QJsonDocument(connectCmd).toJson(QJsonDocument::Compact) + '\n');
    client.flush();
    QVERIFY(server.waitForClientData(3000));

    QString lastState;
    for (int attempt = 0; attempt < 10 && lastState != QLatin1String("Connected"); ++attempt) {
        if (client.bytesAvailable() == 0 && !client.waitForReadyRead(3000))
            break;
        while (client.canReadLine()) {
            const auto doc = QJsonDocument::fromJson(client.readLine());
            if (!doc.isObject())
                continue;
            const QJsonObject ev = doc.object();
            if (ev.value("ev").toString() == QLatin1String("state"))
                lastState = ev.value("state").toString();
            if (ev.value("ev").toString() == QLatin1String("stats")) {
                QCOMPARE(ev.value("up").toDouble(), 1024.0);
                QCOMPARE(ev.value("down").toDouble(), 2048.0);
            }
        }
    }
    QCOMPARE(lastState, QStringLiteral("Connected"));
    QCOMPARE(server.lastCmd(), QStringLiteral("connect"));

    QJsonObject disconnectCmd;
    disconnectCmd["cmd"] = "disconnect";
    client.write(QJsonDocument(disconnectCmd).toJson(QJsonDocument::Compact) + '\n');
    client.flush();
    QVERIFY(server.waitForClientData(3000));
    lastState.clear();
    for (int attempt = 0; attempt < 10; ++attempt) {
        if (client.bytesAvailable() == 0)
            QVERIFY(client.waitForReadyRead(3000));
        while (client.canReadLine()) {
            const auto doc = QJsonDocument::fromJson(client.readLine());
            if (!doc.isObject())
                continue;
            const QJsonObject ev = doc.object();
            if (ev.value("ev").toString() == QLatin1String("state"))
                lastState = ev.value("state").toString();
        }
        if (lastState == QStringLiteral("Disconnected"))
            break;
    }
    QCOMPARE(lastState, QStringLiteral("Disconnected"));
}

// A double is only worth what its contract is worth. The real helper answers a
// connect that names a file (configPath) with an error and starts nothing, since
// it would open that file as root (TestHelperServer::serverRefusesPathBasedConnect).
// This one reported Connected for it, and connectDisconnectFlow above asserted
// exactly that: a session production never starts.
void TestHelperIpc::pathOnlyConnectIsRefusedAsByTheRealHelper()
{
    const QString token = QStringLiteral("path-only-token");
    MockHelperServer server(token);
    QVERIFY(server.listen());

    QTcpSocket client;
    client.connectToHost(QHostAddress(QStringLiteral("127.0.0.1")), server.port());
    QVERIFY(client.waitForConnected(3000));
    server.acceptPending();
    QVERIFY(mockHelperHandshake(server, client, token));

    QJsonObject connectCmd;
    connectCmd["cmd"] = "connect";
    connectCmd["configPath"] = "/tmp/test.toml";
    client.write(QJsonDocument(connectCmd).toJson(QJsonDocument::Compact) + '\n');
    client.flush();
    QVERIFY(server.waitForClientData(3000));

    QString error;
    QStringList states;
    for (int attempt = 0; attempt < 10 && error.isEmpty(); ++attempt) {
        if (client.bytesAvailable() == 0 && !client.waitForReadyRead(3000))
            break;
        while (client.canReadLine()) {
            const QJsonObject ev = QJsonDocument::fromJson(client.readLine()).object();
            if (ev.value("ev").toString() == QLatin1String("error"))
                error = ev.value("msg").toString();
            else if (ev.value("ev").toString() == QLatin1String("state"))
                states << ev.value("state").toString();
        }
    }
    QVERIFY2(error.contains(QStringLiteral("inline configToml")), qPrintable(error));
    QVERIFY2(states.isEmpty(), qPrintable(states.join(QLatin1Char(','))));
    // Refused, not dropped: the session that sent it is still the helper's client.
    QVERIFY(server.authed());
}

void TestHelperIpc::preAuthCommandsRejected()
{
    MockHelperServer server(QStringLiteral("tok"));
    QVERIFY(server.listen());

    QTcpSocket client;
    client.connectToHost(QHostAddress(QStringLiteral("127.0.0.1")), server.port());
    QVERIFY(client.waitForConnected(3000));
    server.acceptPending();

    QJsonObject connectCmd;
    connectCmd["cmd"] = "connect";
    client.write(QJsonDocument(connectCmd).toJson(QJsonDocument::Compact) + '\n');
    client.flush();
    QVERIFY(server.waitForClientData(3000));
    QVERIFY(client.waitForDisconnected(3000));
    QVERIFY(!server.authed());
}

QTEST_MAIN(TestHelperIpc)
#include "test_helper_ipc.moc"
