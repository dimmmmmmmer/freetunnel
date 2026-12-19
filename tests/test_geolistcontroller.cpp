// cppcheck-suppress-file missingIncludeSystem
#include "core/GeoListController.h"
#include <QTemporaryDir>
#include <QTcpServer>
#include <QTcpSocket>
#include <QtTest>
using namespace freetunnel;
class TestGeoListController : public QObject {
    Q_OBJECT
private slots:
    void refreshIntervalsRespectAgeAndNever() {
        const auto now = QDateTime::currentDateTimeUtc();
        for (int hours : {1, 2, 5, 24}) {
            QVERIFY(!GeoListController::updateDue(now.addSecs(-hours * 3600 + 1), now, hours));
            QVERIFY(GeoListController::updateDue(now.addSecs(-hours * 3600), now, hours));
            QVERIFY(!GeoListController::updateDue(now.addSecs(60), now, hours));
        }
        QVERIFY(!GeoListController::updateDue(now.addDays(-10), now, 0));
        QVERIFY(GeoListController::updateDue({}, now, 0));
    }
    void disabledListsAreNotLoadedOrFetched() {
        QTemporaryDir directory;
        GeoListController controller(directory.path());
        GeoListDefinition def; def.source = QStringLiteral("https://example.org/list");
        controller.setDefinitions({def}, 24);
        QVERIFY(!controller.state(def).loaded);
        QVERIFY(!controller.state(def).busy);
    }
    void onlyChangedEntriesUpdateRouting() {
        QTemporaryDir directory;
        QTcpServer server;
        QVERIFY(server.listen(QHostAddress::LocalHost));
        QByteArray payload = "domain:one.test\nkeyword:skip\n";
        connect(&server, &QTcpServer::newConnection, &server, [&] {
            auto *socket = server.nextPendingConnection();
            connect(socket, &QTcpSocket::readyRead, socket, [socket, payload] {
                if (!socket->canReadLine()) return;
                socket->readAll();
                socket->write("HTTP/1.1 200 OK\r\nConnection: close\r\nContent-Length: "
                              + QByteArray::number(payload.size()) + "\r\n\r\n" + payload);
                socket->disconnectFromHost();
            });
        });
        GeoListDefinition def;
        def.source = QStringLiteral("http://127.0.0.1:%1/list").arg(server.serverPort());
        def.enabled = true;
        CachedGeoList cached;
        QString error;
        QVERIFY(GeoListCache(directory.path()).store(def.source, def.kind, def.direction,
                                                     "domain:one.test", &cached, &error));
        GeoListController controller(directory.path());
        QSignalSpy changes(&controller, &GeoListController::rulesChanged);
        controller.setDefinitions({def}, 0);
        QCOMPARE(changes.size(), 0); // Loading state alone.
        QTRY_COMPARE(changes.size(), 1);
        QCOMPARE(changes.first().first().toString(), GeoListController::key(def));
        controller.refresh(def);
        QTRY_VERIFY(!controller.state(def).busy);
        QCOMPARE(controller.state(def).list.stats.skipped, 1);
        QCOMPARE(changes.size(), 1); // New metadata, same rules.
        payload = "# empty\n";
        controller.refresh(def);
        QTRY_VERIFY(!controller.state(def).busy);
        QVERIFY(!controller.state(def).error.isEmpty());
        QCOMPARE(changes.size(), 1);
        payload = "full:two.test\n";
        controller.refresh(def);
        QTRY_COMPARE(changes.size(), 2);
        QCOMPARE(controller.state(def).list.entries, (std::vector<std::string>{"two.test"}));
    }
    void loadsCacheAndSharesAcrossProfiles() {
        QTemporaryDir directory;
        GeoListDefinition def; def.source = QStringLiteral("https://example.org/list"); def.enabled = true;
        CachedGeoList result; QString error;
        QVERIFY(GeoListCache(directory.path()).store(def.source, def.kind, def.direction,
                                                      "domain:example.org", &result, &error));
        GeoListController controller(directory.path());
        auto disabled = def; disabled.enabled = false; disabled.id = QStringLiteral("other-profile");
        controller.setDefinitions({def, disabled}, 0);
        QTRY_VERIFY(controller.state(def).loaded);
        QVERIFY(!controller.state(def).busy);
        QCOMPARE(controller.state(def).list.entries, result.entries);
        QCOMPARE(controller.state(disabled).list.entries, result.entries);
        auto otherDirection = def; otherDirection.direction = GeoDirection::Bypass;
        QVERIFY(controller.state(otherDirection).list.entries.empty());
    }
};
QTEST_GUILESS_MAIN(TestGeoListController)
#include "test_geolistcontroller.moc"
