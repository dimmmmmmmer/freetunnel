// cppcheck-suppress-file missingIncludeSystem
// Everything on the Settings page: the preference setters, the log path, launch
// at login, and the hotkey fields.
//
// BackendSettings.cpp sat at 9.8% line coverage and PlatformAutoStart.cpp at
// exactly 0% — the switch that decides whether the app starts with the machine
// had never been executed by a test. These are all small functions, which is
// precisely why they rot unnoticed: a setter that forgets persistSettings()
// looks correct in review and silently drops the preference on restart.
#include <QtTest>

#include <QScopeGuard>

#include <QDir>
#include <QFile>
#include <QSettings>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>

#include "app/Backend.h"
#include "app/PlatformAutoStart.h"

class TestBackendSettings : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void init();

    void preferencesSurviveARestart();
    void networkPoliciesRemainIndependent();
    void networkPolicyDebouncesAndHonorsManualControl();
    void retriesPersistTheLatestSettings();
    void lastSessionIncludesPartialTickAndSurvivesFailedConnect();
    void preferencesSurviveARestart_data();
    void settingTheSameValueIsSilent();
    void languageChangeAnnouncesTheNewLanguage();
    void logPathFallsBackToTheAppDataDirectory();

    void hotkeyFieldsPersistAndAnnounce();
    void hotkeyFieldsPersistAndAnnounce_data();
    void physicalKeyPositionsMapToLetters();
    void unknownScanCodesMapToNothing();
    void hotkeysAreUnsupportedOnAWaylandSessionEvenUnderXWayland();
    void onlyCombosWithAModifierCanBeGlobal_data();
    void onlyCombosWithAModifierCanBeGlobal();
    void hotkeySuspensionIsCounted();

    void autoStartWritesAnAutostartEntry();
    void autoStartRemovalTakesTheEntryAway();

    void theCredentialWarningIsStableAndOnlyAnnouncedWhenItMoves();

private:
    QTemporaryDir m_home;
};

void TestBackendSettings::initTestCase()
{
    QVERIFY(m_home.isValid());
    qputenv("XDG_CONFIG_HOME", m_home.path().toUtf8());
    qputenv("XDG_DATA_HOME", m_home.path().toUtf8());
    QStandardPaths::setTestModeEnabled(true);
    QCoreApplication::setOrganizationName(QStringLiteral("FreeTunnelTest"));
    QCoreApplication::setApplicationName(QStringLiteral("BackendSettingsTest"));
}

void TestBackendSettings::init()
{
    QSettings s;
    s.clear();
    s.sync();
}

void TestBackendSettings::retriesPersistTheLatestSettings()
{
    const auto original = QSettings::defaultFormat();
    const auto restore = qScopeGuard([&] { QSettings::setDefaultFormat(original); });
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QTemporaryDir temp;
    QVERIFY(temp.isValid());
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, temp.path());
    const auto resetPath = qScopeGuard([&] {
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, m_home.path());
    });
    const auto target = QSettings().fileName();
    // A directory in place of the destination file forces a real write failure
    // even on CI accounts that ignore read-only permission bits.
    QVERIFY(QDir().mkpath(target));
    Backend backend;
    QSignalSpy errors(&backend, &Backend::errorOccurred);
    backend.setThemeMode("light");
    QVERIFY(backend.m_saveRetry.isActive());
    backend.setThemeMode("system");
    QVERIFY(QDir().rmdir(target));
    QTRY_VERIFY(!backend.m_saveRetry.isActive());
    QVERIFY(QFileInfo(target).isFile());
    QCOMPARE(loadAppSettings().theme_mode, "system");
    QCOMPARE(errors.size(), 0);
    QVERIFY(!backend.connected());
}

void TestBackendSettings::lastSessionIncludesPartialTickAndSurvivesFailedConnect()
{
    Backend backend;
    using State = VpnHelperClient::State;
    QVERIFY(backend.lastSession().isEmpty());
    backend.applyVpnClientState(State::Connected);
    emit backend.m_client.tunnelStats(1200000, 3200000);
    backend.onStatsTick();
    emit backend.m_client.tunnelStats(123, 456);
    QCOMPARE(backend.peakDown(), "3.2");
    QCOMPARE(backend.peakUp(), "1.2");
    backend.applyVpnClientState(State::Disconnecting);
    backend.applyVpnClientState(State::Disconnected);
    const auto last = backend.lastSession();
    QCOMPARE(last.value("up").toULongLong(), 1200123ULL);
    QCOMPARE(last.value("down").toULongLong(), 3200456ULL);
    QVERIFY(!last.value("duration").toString().isEmpty());
    backend.applyVpnClientState(State::Connecting);
    backend.applyVpnClientState(State::Error);
    QCOMPARE(backend.lastSession(), last);
    backend.applyVpnClientState(State::Connected);
    QCOMPARE(backend.peakDown(), "0.0");
    QVERIFY(backend.downHistory().isEmpty());
}

// A preference the app forgets is worse than one it never offered.
//
// One setter per case, on its own Backend. Exercising several together hides the
// bug this is here to catch: persistSettings() writes the WHOLE settings struct,
// so the next setter in the sequence saves the previous one's value for it and a
// setter that forgot to persist still looks like it works.
void TestBackendSettings::networkPoliciesRemainIndependent()
{
    using namespace freetunnel;
    QSettings().clear();
    const NetworkLink home{Transport::Wifi, "wifi", "Home"};
    const NetworkLink unknown{Transport::Wifi, "wifi", {}};
    const NetworkLink mobile{Transport::Mobile, "modem", {}};
    QVERIFY(!validWifiName(QString(17, QChar(0x044f))));
    QVERIFY(!validWifiName(QStringLiteral(" ")));
    QVERIFY(wifiNameFromBytes(QByteArray::fromHex("ff")).isEmpty());
    Backend backend;
    auto draft = backend.networkRules();
    QVERIFY(!draft.value("active").toBool());
    QCOMPARE(draft.value("delaySeconds").toInt(), 10);
    QCOMPARE(draft.value("connectDelaySeconds").toInt(), 0);
    QCOMPARE(networkDelay(11, 0), 0);
    draft["connectDelaySeconds"] = 5;
    draft["delaySeconds"] = 30;
    draft["excluded"] = QVariantMap{{"names", QStringList{"Home", "Home"}},
                                    {"patterns", QStringList{"A.[?]**"}}, {"mobile", true}};
    draft["included"] = QVariantMap{{"names", QStringList{"Cafe"}}, {"ethernet", true}};
    QVERIFY(backend.saveNetworks(draft));
    auto rules = loadAppSettings().networks;
    QCOMPARE(rules.excluded.names, QStringList{"Home"});
    QCOMPARE(rules.delaySeconds, 30);
    QCOMPARE(rules.connectDelaySeconds, 5);
    QCOMPARE(rules.excluded.patterns, QStringList{"A.[?]**"});
    QVERIFY(!rules.shouldConnect({Transport::Wifi, "wifi", QString::fromUtf8("A.[🚲]")}));
    QVERIFY(!rules.shouldConnect({Transport::Wifi, "wifi", "A.[x]/abc"}));
    QVERIFY(rules.shouldConnect({Transport::Wifi, "wifi", "Ax[y]"}));
    QVERIFY(rules.shouldConnect({Transport::Wifi, "wifi", "A.[xx]"}));
    QVERIFY(rules.shouldConnect({Transport::Wifi, "wifi", "a.[y]"}));
    QVERIFY(!matchesWifiPattern("*", {}));
    QVERIFY(!matchesWifiPattern("Home*", "MyHome"));
    QVERIFY(matchesWifiPattern("Home*", "Home"));
    QVERIFY(!rules.shouldConnect(home));
    QVERIFY(!rules.shouldConnect(mobile));
    QVERIFY(rules.shouldConnect(unknown));
    rules.through = true;
    QVERIFY(!rules.shouldConnect(home));
    QVERIFY(!rules.shouldConnect(unknown));
    QVERIFY(rules.shouldConnect({Transport::Wifi, "wifi", "Cafe"}));
    QVERIFY(!rules.shouldConnect({Transport::Wifi, "wifi", "cafe"}));
    QVERIFY(rules.shouldConnect({Transport::Ethernet, "cable", {}}));
    rules.included.wifi = true;
    QVERIFY(rules.shouldConnect(home));
    QVERIFY(!rules.needsName());
    draft["included"] = QVariantMap{{"names", QStringList{" "}}};
    QVERIFY(!backend.saveNetworks(draft));
    QCOMPARE(loadAppSettings().networks.included.names, QStringList{"Cafe"});
    QSettings().clear();
}

void TestBackendSettings::networkPolicyDebouncesAndHonorsManualControl()
{
    using namespace freetunnel;
    NetworkMonitor monitor;
    NetworkRules rules;
    rules.excluded.names = {"Home"};
    const NetworkLink home{Transport::Wifi, "wifi", "Home"};
    const NetworkLink outside{Transport::Wifi, "wifi", "Office"};
    QVERIFY(!monitor.observe(outside, rules));
    rules.active = true;
    NetworkMonitor timed;
    QVERIFY(!timed.observe(home, rules, true, 1000));
    QCOMPARE(timed.deadline(), 11000);
    QCOMPARE(timed.status(), QStringLiteral("stopDelay"));
    QCOMPARE(timed.secondsRemaining(1001), 10);
    QCOMPARE(timed.secondsRemaining(10999), 1);
    QVERIFY(!timed.observe(home, rules, true, 10000));
    QCOMPARE(timed.deadline(), 11000);
    QVERIFY(timed.observe(outside, rules, true, 11000) == true);
    QCOMPARE(timed.deadline(), 0);
    QVERIFY(!timed.observe(home, rules, true, 12000));
    timed.manual(true);
    QVERIFY(!timed.observe(home, rules, true, 22000));
    QVERIFY(timed.status().isEmpty());
    QVERIFY(timed.observe(outside, rules, true, 23000) == true);
    QVERIFY(!timed.observe(home, rules, true, 24000));
    QVERIFY(timed.observe(home, rules, true, 34000) == false);
    QCOMPARE(timed.status(), QStringLiteral("bypass"));
    timed.manual(false);
    QVERIFY(!timed.observe(home, rules));
    QCOMPARE(timed.status(), QStringLiteral("manual"));
    NetworkRules only;
    only.active = only.through = true;
    only.included.names = {"Home"};
    NetworkMonitor immediate;
    QVERIFY(immediate.observe(home, only, false, 1000) == true);
    QVERIFY(immediate.observe(outside, only, true, 1001) == false);
    QCOMPARE(immediate.deadline(), 0);
    only.connectDelaySeconds = 5;
    only.included.mobile = true;
    NetworkMonitor delayed;
    QVERIFY(!delayed.observe(home, only, false, 1000));
    QCOMPARE(delayed.status(), QStringLiteral("delay"));
    QCOMPARE(delayed.deadline(), 6000);
    QVERIFY(!delayed.observe(home, only, false, 5999));
    QVERIFY(delayed.observe(home, only, false, 6000) == true);
    QVERIFY(delayed.status().isEmpty());
    QVERIFY(delayed.observe(outside, only, true, 6001) == false);
    QVERIFY(!delayed.observe(home, only, false, 7000));
    QVERIFY(delayed.observe({Transport::Mobile, "sim", {}}, only, false, 8000) == true);
    QCOMPARE(delayed.deadline(), 0);
    QVERIFY(!delayed.observe(home, only, false, 9000));
    delayed.manual(false);
    QVERIFY(!delayed.observe(home, only, false, 15000));
    QCOMPARE(delayed.status(), QStringLiteral("manual"));
    QVERIFY(!delayed.observe({Transport::Offline, {}, {}}, only));
    QVERIFY(!delayed.observe(home, only));
    QVERIFY(delayed.manualChoice());
    QVERIFY(!delayed.observe(outside, only));
    QVERIFY(!delayed.manualChoice());
    NetworkMonitor unknownWifi;
    const NetworkLink weak{Transport::Wifi, "en0/192.168.1.1", {}, false};
    QVERIFY(unknownWifi.observe(weak, rules) == true);
    unknownWifi.manual();
    QVERIFY(!unknownWifi.observe({Transport::Offline, {}, {}}, rules));
    QVERIFY(unknownWifi.observe(weak, rules) == true);
    rules.delaySeconds = 0;
    QVERIFY(NetworkMonitor{}.observe(home, rules, true, 1000) == false);
    monitor.manual();
    QVERIFY(!monitor.observe(outside, rules));
    QVERIFY(!monitor.observe(home, rules));
    QVERIFY(!monitor.observe(outside, rules));
    QVERIFY(!monitor.observe(home, rules));
    QVERIFY(monitor.observe(home, rules) == false);
    monitor.manual();
    QVERIFY(!monitor.observe(home, rules));
    QVERIFY(!monitor.observe({}, rules));
    QVERIFY(monitor.observe(outside, rules) == true);
    QVERIFY(!monitor.observe(outside, rules));
    QVERIFY(!monitor.observe({Transport::Offline, {}, {}}, rules));
    QVERIFY(monitor.observe(outside, rules) == true);
}

void TestBackendSettings::preferencesSurviveARestart_data()
{
    QTest::addColumn<QString>("key");
    QTest::newRow("language") << QStringLiteral("language");
    QTest::newRow("themeMode") << QStringLiteral("themeMode");
    QTest::newRow("minimizeToTray") << QStringLiteral("minimizeToTray");
    QTest::newRow("autoConnect") << QStringLiteral("autoConnect");
    QTest::newRow("killSwitch") << QStringLiteral("killSwitch");
    QTest::newRow("killSwitchPortsFromConfig") << QStringLiteral("killSwitchPortsFromConfig");
    QTest::newRow("verboseLogs") << QStringLiteral("verboseLogs");
    QTest::newRow("loggingEnabled") << QStringLiteral("loggingEnabled");
}

void TestBackendSettings::preferencesSurviveARestart()
{
    QFETCH(QString, key);
    QSettings().clear();

    // Each preference is set to the opposite of its default, alone.
    {
        Backend backend;
        if (key == QLatin1String("language"))
            backend.setLanguage(QStringLiteral("ru"));
        else if (key == QLatin1String("themeMode"))
            backend.setThemeMode(QStringLiteral("dark"));
        else if (key == QLatin1String("minimizeToTray"))
            backend.setMinimizeToTray(true);
        else if (key == QLatin1String("autoConnect"))
            backend.setAutoConnect(true);
        else if (key == QLatin1String("killSwitch"))
            backend.setKillSwitch(false);
        else if (key == QLatin1String("killSwitchPortsFromConfig"))
            backend.setKillSwitchPortsFromConfig(true);
        else if (key == QLatin1String("verboseLogs"))
            backend.setVerboseLogs(true);
        else if (key == QLatin1String("loggingEnabled"))
            backend.setLoggingEnabled(false);
        else
            QFAIL("unknown preference");
    }

    Backend restarted;
    if (key == QLatin1String("language"))
        QCOMPARE(restarted.language(), QStringLiteral("ru"));
    else if (key == QLatin1String("themeMode"))
        QCOMPARE(restarted.themeMode(), QStringLiteral("dark"));
    else if (key == QLatin1String("minimizeToTray"))
        QCOMPARE(restarted.minimizeToTray(), true);
    else if (key == QLatin1String("autoConnect"))
        QCOMPARE(restarted.autoConnect(), true);
    else if (key == QLatin1String("killSwitch"))
        QCOMPARE(restarted.killSwitch(), false);
    else if (key == QLatin1String("killSwitchPortsFromConfig"))
        QCOMPARE(restarted.killSwitchPortsFromConfig(), true);
    else if (key == QLatin1String("verboseLogs"))
        QCOMPARE(restarted.verboseLogs(), true);
    else if (key == QLatin1String("loggingEnabled"))
        QCOMPARE(restarted.loggingEnabled(), false);
}

// Every setter guards on "did this actually change". QML binds two ways, so a
// setter that signals unconditionally can bounce a property back and forth
// between the view and the model — and setKillSwitch would rebuild a live tunnel
// for a value that did not move.
void TestBackendSettings::settingTheSameValueIsSilent()
{
    Backend backend;
    backend.setThemeMode(QStringLiteral("dark"));
    backend.setMinimizeToTray(true);
    backend.setAutoConnect(true);
    backend.setKillSwitch(true);
    backend.setKillSwitchPortsFromConfig(true);
    backend.setVerboseLogs(true);
    backend.setLoggingEnabled(true);

    QSignalSpy changed(&backend, &Backend::settingsChanged);
    backend.setThemeMode(QStringLiteral("dark"));
    backend.setMinimizeToTray(true);
    backend.setAutoConnect(true);
    backend.setKillSwitch(true);
    backend.setKillSwitchPortsFromConfig(true);
    backend.setVerboseLogs(true);
    backend.setLoggingEnabled(true);
    QCOMPARE(changed.count(), 0);

    // ...and a real change still gets through.
    backend.setThemeMode(QStringLiteral("light"));
    QCOMPARE(changed.count(), 1);
}

// The whole UI re-translates on this signal, so it has to carry the language
// that was actually applied.
void TestBackendSettings::languageChangeAnnouncesTheNewLanguage()
{
    Backend backend;
    QSignalSpy language(&backend, &Backend::languageChanged);
    backend.setLanguage(QStringLiteral("ru"));
    QCOMPARE(language.count(), 1);
    QCOMPARE(language.at(0).at(0).toString(), QStringLiteral("ru"));
    QCOMPARE(backend.language(), QStringLiteral("ru"));

    backend.setLanguage(QStringLiteral("ru"));
    QCOMPARE(language.count(), 1); // unchanged: no re-translation storm
}

// "Open log folder" and the log writer both go through logPath(). With no
// configured path it must resolve into the app's own data directory — an empty
// setting once sent it to a world-writable /tmp default.
void TestBackendSettings::logPathFallsBackToTheAppDataDirectory()
{
    QSettings s;
    s.setValue(QStringLiteral("logs/path"), QString());
    s.sync();

    Backend backend;
    const QString p = backend.logPath();
    QVERIFY2(!p.isEmpty(), "logPath() is empty — the log would go nowhere");
    QVERIFY2(p.endsWith(QStringLiteral(".log")), qPrintable(p));
    const QString appData = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QVERIFY2(p.startsWith(appData), qPrintable(p + QStringLiteral(" not under ") + appData));
}

// Same isolation as the preferences above, and for the same reason.
void TestBackendSettings::hotkeyFieldsPersistAndAnnounce_data()
{
    QTest::addColumn<QString>("field");
    QTest::newRow("toggle") << QStringLiteral("toggle");
    QTest::newRow("connect") << QStringLiteral("connect");
    QTest::newRow("disconnect") << QStringLiteral("disconnect");
    QTest::newRow("enabled") << QStringLiteral("enabled");
}

void TestBackendSettings::hotkeyFieldsPersistAndAnnounce()
{
    QFETCH(QString, field);
    QSettings().clear();
    const QString seq = QStringLiteral("Ctrl+Alt+1");

    {
        Backend backend;
        QSignalSpy hotkeys(&backend, &Backend::hotkeysChanged);
        if (field == QLatin1String("toggle"))
            backend.setHotkeyToggle(seq);
        else if (field == QLatin1String("connect"))
            backend.setHotkeyConnect(seq);
        else if (field == QLatin1String("disconnect"))
            backend.setHotkeyDisconnect(seq);
        else
            backend.setHotkeysEnabled(true); // off until turned on
        QCOMPARE(hotkeys.count(), 1);

        // Re-assigning the same value must not re-register the grabs.
        if (field == QLatin1String("toggle"))
            backend.setHotkeyToggle(seq);
        else if (field == QLatin1String("connect"))
            backend.setHotkeyConnect(seq);
        else if (field == QLatin1String("disconnect"))
            backend.setHotkeyDisconnect(seq);
        else
            backend.setHotkeysEnabled(true);
        QCOMPARE(hotkeys.count(), 1);
    }

    Backend restarted;
    if (field == QLatin1String("toggle"))
        QCOMPARE(restarted.hotkeyToggle(), seq);
    else if (field == QLatin1String("connect"))
        QCOMPARE(restarted.hotkeyConnect(), seq);
    else if (field == QLatin1String("disconnect"))
        QCOMPARE(restarted.hotkeyDisconnect(), seq);
    else
        QCOMPARE(restarted.hotkeysEnabled(), true);
}

void TestBackendSettings::onlyCombosWithAModifierCanBeGlobal_data()
{
    QTest::addColumn<QString>("sequence");
    QTest::addColumn<bool>("safe");
    QTest::newRow("Ctrl+Shift") << QStringLiteral("Ctrl+Shift+T") << true;
    QTest::newRow("Alt") << QStringLiteral("Alt+1") << true;
    QTest::newRow("Meta") << QStringLiteral("Meta+K") << true;
    QTest::newRow("F5 alone") << QStringLiteral("F5") << true;
    QTest::newRow("F12 alone") << QStringLiteral("F12") << true;
    QTest::newRow("F13 alone") << QStringLiteral("F13") << false;
    QTest::newRow("Enter") << QStringLiteral("Return") << false;
    QTest::newRow("a letter") << QStringLiteral("A") << false;
    QTest::newRow("Shift is typing") << QStringLiteral("Shift+A") << false;
    QTest::newRow("Space") << QStringLiteral("Space") << false;
    QTest::newRow("nothing") << QString() << false;
}

// A global hotkey takes its combo away from every other application. The field
// used to record any key at all, so Enter pressed to confirm it — or a letter —
// became a system-wide grab, saved and re-registered on every launch.
void TestBackendSettings::onlyCombosWithAModifierCanBeGlobal()
{
    QFETCH(QString, sequence);
    QFETCH(bool, safe);
    QCOMPARE(Backend::isSafeGlobalHotkey(sequence), safe);
}

// Capture passes from one field to the next with the new one starting before
// the old one ends, so a plain flag would switch the hotkeys back on under the
// field now recording. And an extra "resume" must not leave a debt behind.
void TestBackendSettings::hotkeySuspensionIsCounted()
{
    Backend backend;
    QVERIFY(!backend.hotkeysSuspended());
    backend.suspendHotkeys(true);  // field B starts recording
    backend.suspendHotkeys(true);
    backend.suspendHotkeys(false); // field A stops
    QVERIFY(backend.hotkeysSuspended());
    backend.suspendHotkeys(false);
    QVERIFY(!backend.hotkeysSuspended());
    backend.suspendHotkeys(false);
    backend.suspendHotkeys(true);
    QVERIFY(backend.hotkeysSuspended());
    backend.suspendHotkeys(false);
    QVERIFY(!backend.hotkeysSuspended());
}

// The hotkey field records the physical key position, not the character the
// current layout produces, so a shortcut captured on a Russian layout still
// fires on a US one. The map is per-platform; check this platform's.
void TestBackendSettings::physicalKeyPositionsMapToLetters()
{
    Backend backend;
#if defined(Q_OS_MACOS)
    // Qt's cocoa plugin leaves nativeScanCode at zero and puts the kVK_* code in
    // nativeVirtualKey, so the scan code is deliberately given as something that
    // would be wrong if it were read: every key used to capture as "A", because
    // the zero it was reading IS kVK_ANSI_A.
    QCOMPARE(backend.physicalLetterForKey(0, 12), QStringLiteral("Q"));
    QCOMPARE(backend.physicalLetterForKey(0, 0), QStringLiteral("A"));
    QCOMPARE(backend.physicalLetterForKey(0, 6), QStringLiteral("Z"));
    QCOMPARE(backend.physicalLetterForKey(0x1E, 3), QStringLiteral("F"));
#elif defined(Q_OS_WIN)
    QCOMPARE(backend.physicalLetterForKey(0x10, 0), QStringLiteral("Q"));
    QCOMPARE(backend.physicalLetterForKey(0x1E, 0), QStringLiteral("A"));
    QCOMPARE(backend.physicalLetterForKey(0x2C, 0), QStringLiteral("Z"));
#else
    QCOMPARE(backend.physicalLetterForKey(24, 0), QStringLiteral("Q"));
    QCOMPARE(backend.physicalLetterForKey(38, 0), QStringLiteral("A"));
    QCOMPARE(backend.physicalLetterForKey(52, 0), QStringLiteral("Z"));
#endif
}

// A modifier, a function key or anything else that is not a letter position has
// to come back empty rather than as some arbitrary letter — the field falls back
// to Qt's own key text in that case.
void TestBackendSettings::unknownScanCodesMapToNothing()
{
    Backend backend;
    QVERIFY(backend.physicalLetterForKey(9999, 9999).isEmpty());
    QVERIFY(backend.physicalLetterForKey(0xFFFFFFFFu, 0xFFFFFFFFu).isEmpty());
}

// Launch at login. Only exercised where the entry is a file under a directory
// this test controls: on macOS it is a LaunchAgent in the real ~/Library and on
// Windows a real HKCU\...\Run value, and a test has no business registering the
// test binary to start with the user's machine.
void TestBackendSettings::autoStartWritesAnAutostartEntry()
{
#if defined(Q_OS_MACOS) || defined(Q_OS_WIN)
    QSKIP("would write a real LaunchAgent / Run key outside the test scope");
#else
    Backend backend;
    QVERIFY(!backend.autoStart()); // nothing registered in a fresh scope

    QSignalSpy changed(&backend, &Backend::settingsChanged);
    backend.setAutoStart(true);
    QCOMPARE(changed.count(), 1);
    QVERIFY(backend.autoStart());

    const QString entry = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
            + QStringLiteral("/autostart/freetunnel.desktop");
    QVERIFY2(QFileInfo::exists(entry), qPrintable(entry));

    QFile f(entry);
    QVERIFY(f.open(QIODevice::ReadOnly));
    const QString body = QString::fromUtf8(f.readAll());
    QVERIFY2(body.contains(QStringLiteral("Type=Application")), qPrintable(body));
    QVERIFY2(body.contains(QStringLiteral("X-GNOME-Autostart-enabled=true")), qPrintable(body));
    // Exec= is word-split like a shell command line, so the program path must be
    // quoted or an install directory with a space starts the wrong thing.
    const QString exec = body.section(QStringLiteral("Exec="), 1).section(QLatin1Char('\n'), 0, 0);
    QVERIFY2(exec.startsWith(QLatin1Char('"')) && exec.endsWith(QLatin1Char('"')),
             qPrintable(exec));
    QVERIFY2(exec.contains(QCoreApplication::applicationFilePath()), qPrintable(exec));
#endif
}

void TestBackendSettings::autoStartRemovalTakesTheEntryAway()
{
#if defined(Q_OS_MACOS) || defined(Q_OS_WIN)
    QSKIP("would touch a real LaunchAgent / Run key outside the test scope");
#else
    Backend backend;
    backend.setAutoStart(true);
    QVERIFY(backend.autoStart());

    backend.setAutoStart(false);
    QVERIFY2(!backend.autoStart(), "the app would still start with the machine");
    const QString entry = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
            + QStringLiteral("/autostart/freetunnel.desktop");
    QVERIFY2(!QFileInfo::exists(entry), qPrintable(entry));
#endif
}

// Global hotkeys are X11 grabs, and a Wayland compositor never feeds one. The
// check used to look only at the Qt platform name, which says "xcb" under
// XWayland — so on a Wayland session started that way the app reported hotkeys as
// available, bound them, and they silently never fired. The warning even used to
// send people down that road. What decides is the session, not the plugin.
void TestBackendSettings::hotkeysAreUnsupportedOnAWaylandSessionEvenUnderXWayland()
{
    const QByteArray savedDisplay = qgetenv("WAYLAND_DISPLAY");
    const QByteArray savedType = qgetenv("XDG_SESSION_TYPE");
    auto restore = qScopeGuard([&] {
        savedDisplay.isEmpty() ? qunsetenv("WAYLAND_DISPLAY")
                               : qputenv("WAYLAND_DISPLAY", savedDisplay);
        savedType.isEmpty() ? qunsetenv("XDG_SESSION_TYPE")
                            : qputenv("XDG_SESSION_TYPE", savedType);
    });

    Backend backend;
    // The test runs under the offscreen plugin, whose name contains no "wayland" —
    // exactly the blind spot XWayland exploited.
    qunsetenv("WAYLAND_DISPLAY");
    qunsetenv("XDG_SESSION_TYPE");
    QVERIFY2(backend.hotkeysSupported(), "no Wayland in sight, yet hotkeys were refused");

    qputenv("WAYLAND_DISPLAY", "wayland-0");
    QVERIFY2(!backend.hotkeysSupported(), "a running Wayland compositor was not noticed");

    qunsetenv("WAYLAND_DISPLAY");
    qputenv("XDG_SESSION_TYPE", "wayland");
    QVERIFY2(!backend.hotkeysSupported(), "a Wayland session type was not noticed");

    // Case is not the session's business to get right.
    qputenv("XDG_SESSION_TYPE", "Wayland");
    QVERIFY(!backend.hotkeysSupported());

    qputenv("XDG_SESSION_TYPE", "x11");
    QVERIFY(backend.hotkeysSupported());
}

QTEST_MAIN(TestBackendSettings)
// The credential-storage banner is read from three separate bindings on the
// Settings page, and answering it spawns a subprocess behind a nested event loop
// on the GUI thread — so every visit to that page stalled the interface three
// times for an answer that had not changed. It is answered once now.
//
// The other half is the signal. It was declared as the property's NOTIFY and had
// no sender anywhere in the tree, so the banner never cleared and never appeared
// while the app was running. Asking again has to announce a change and stay
// quiet otherwise, or a cached value that never announces is strictly worse than
// no cache at all.
void TestBackendSettings::theCredentialWarningIsStableAndOnlyAnnouncedWhenItMoves()
{
    Backend backend;
    const QString first = backend.credentialStorageWarning();
    QCOMPARE(backend.credentialStorageWarning(), first);

    QSignalSpy changed(&backend, &Backend::credentialStorageChanged);
    backend.recheckCredentialStorage();
    QCOMPARE(backend.credentialStorageWarning(), first);
    QCOMPARE(changed.count(), 0); // nothing about this machine changed in between
}

#include "test_backend_settings.moc"
