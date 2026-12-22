// cppcheck-suppress-file missingIncludeSystem
#include <QtTest>

#include <QCoreApplication>
#include <QFile>
#include <QScopeGuard>
#include <QSettings>
#include <QTemporaryDir>

#include "core/AppSettings.h"
#include "core/BypassRules.h"

// Round-trip coverage for the settings store, including the global-hotkey
// fields. QSettings is redirected to a temp dir so the test never touches the
// real user scope.
class TestAppSettings : public QObject {
    Q_OBJECT
    QTemporaryDir m_dir;

private slots:
    void initTestCase();
    void defaultsWhenEmpty();
    void geoDefaultsAreOnlySeededOnce();
    void theRecommendedListIsExactlyTheSharedFile();
    void theDefaultExcludedRoutesAreExactlyTheSharedFile();
    void roundTrip();
    void profilesPreserveOrder();
    void modeListsMigrateAndSurviveRestart();
    void upgrade_data();
    void upgrade();
    void geoListsStayWithTheirProfile();
    void geoRefreshSettingMigratesAndValidates();
    void theInsecureTmpLogPathIsMigratedOnLoad();
    void theDefaultExcludedRoutesCoverThePrivateRanges();
    void anExcludedRouteOfEveryAddressIsDroppedOnLoad();
    void hotkeysNobodyChoseAreTurnedOffOnce_data();
    void hotkeysNobodyChoseAreTurnedOffOnce();
};

void TestAppSettings::initTestCase() {
    // A unique org/app + IniFormat redirected to a temp dir keeps the test
    // fully hermetic and away from the real "FreeTunnel" store on every
    // platform (macOS NativeFormat goes through cfprefsd, which ignores setPath).
    QCoreApplication::setOrganizationName(QStringLiteral("FreeTunnelTest"));
    QCoreApplication::setApplicationName(QStringLiteral("AppSettingsTest"));
    QVERIFY(m_dir.isValid());
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, m_dir.path());
}

void TestAppSettings::defaultsWhenEmpty() {
    // Fresh, empty scope yields the documented defaults.
    AppSettings s = loadAppSettings();
    QCOMPARE(s.language, QStringLiteral("en"));
    QCOMPARE(s.theme_mode, QStringLiteral("dark"));
    // Off: the ✕ keeps minimising to the taskbar, as it always did.
    QCOMPARE(s.minimize_to_tray, false);
    QCOMPARE(s.auto_connect_on_start, false);
    QCOMPARE(s.killswitch_enabled, true);
    // Off until the user says otherwise: on, a config decides what gets through
    // the kill switch, which is exactly what the helper stopped letting it do.
    QCOMPARE(s.killswitch_ports_from_config, false);
    QCOMPARE(s.domain_bypass_enabled, true);
    QCOMPARE(s.logging_enabled, true);
    QVERIFY(s.profiles.value(QStringLiteral("Default")).isEmpty());
    const auto lists = s.profile_geo_lists.value(QStringLiteral("Default"));
    QCOMPARE(lists.size(), 2);
    QCOMPARE(lists[0].name, QStringLiteral("Russian sites"));
    QCOMPARE(lists[1].name, QStringLiteral("Russian IP addresses"));
    QCOMPARE(lists[0].kind, freetunnel::GeoListKind::Sites);
    QCOMPARE(lists[1].kind, freetunnel::GeoListKind::Ips);
    for (const auto &list : lists) {
        QVERIFY(list.enabled);
        QCOMPARE(list.direction, freetunnel::GeoDirection::Bypass);
        QVERIFY(list.source.startsWith(QStringLiteral("https://")));
    }
    QVERIFY(!recommendedRussiaDomains().contains(QStringLiteral("*.ru")));
    QVERIFY(!recommendedRussiaDomains().contains(QStringLiteral(".ru")));
    QCOMPARE(s.hotkeys_enabled, false);
    QCOMPARE(s.hotkey_toggle, QStringLiteral("Ctrl+Shift+T"));
    QCOMPARE(s.hotkey_connect, QStringLiteral("Ctrl+Shift+E"));
    QCOMPARE(s.hotkey_disconnect, QStringLiteral("Ctrl+Shift+D"));
    QVERIFY(s.last_config_path.isEmpty());
}

void TestAppSettings::geoDefaultsAreOnlySeededOnce() {
    QSettings settings;
    settings.clear();
    AppSettings fresh = loadAppSettings();
    fresh.profile_geo_lists[QStringLiteral("Default")].clear();
    saveAppSettings(fresh);
    QVERIFY(loadAppSettings().profile_geo_lists.value(QStringLiteral("Default")).isEmpty());
    QVERIFY(loadAppSettings().profiles.value(QStringLiteral("Default")).isEmpty());
    settings.clear();
    settings.setValue("bypass/profile/Default", QStringList{QStringLiteral("existing.example")});
    const AppSettings upgraded = loadAppSettings();
    QCOMPARE(upgraded.profiles.value(QStringLiteral("Default")), QStringList{QStringLiteral("existing.example")});
    QVERIFY(upgraded.profile_geo_lists.value(QStringLiteral("Default")).isEmpty());
    settings.clear();
}

// data/split/recommended-russia.txt is the one list, for this app and the Android one. The
// app has it compiled in (cmake/SharedData.cmake), and what it hands out has to be what
// the file says: every rule in it, in its order, and nothing else. Read here the way the
// Android test reads it: a line is a rule unless it is blank or begins with #.
void TestAppSettings::theRecommendedListIsExactlyTheSharedFile() {
    QFile file(QString::fromUtf8(FT_RECOMMENDED_RUSSIA_FILE));
    QVERIFY2(file.open(QIODevice::ReadOnly), "the shared list can not be read");
    const QByteArray bytes = file.readAll();
    QVERIFY2(!bytes.startsWith("\xEF\xBB\xBF"), "the shared list has a byte order mark");
    QStringList expected;
    for (const QString &raw : QString::fromUtf8(bytes).split(QLatin1Char('\n'))) {
        const QString line = raw.trimmed();
        if (!line.isEmpty() && !line.startsWith(QLatin1Char('#')))
            expected << line;
    }
    QVERIFY2(expected.size() > 50, "the shared list is nearly empty");
    QCOMPARE(recommendedRussiaDomains(), expected);
    // Nothing in it is one the app would drop, nor a rule twice: sanitizing it changes nothing.
    QCOMPARE(sanitizedBypassRules(expected), expected);
    // The Cyrillic domain is in it as typed, and is in the list the app hands out.
    QVERIFY(expected.contains(QStringLiteral("мвд.рф")));
}

// data/split/default-excluded-routes.txt is the other shared list: the excluded routes a new
// installation starts with and "Restore defaults" puts back, one file for this app and the
// Android one. Held to the same rule as the list above: what the app hands out is the file's
// lines, in its order, and nothing else.
void TestAppSettings::theDefaultExcludedRoutesAreExactlyTheSharedFile() {
    QFile file(QString::fromUtf8(FT_DEFAULT_EXCLUDED_ROUTES_FILE));
    QVERIFY2(file.open(QIODevice::ReadOnly), "the shared routes can not be read");
    const QByteArray bytes = file.readAll();
    QVERIFY2(!bytes.startsWith("\xEF\xBB\xBF"), "the shared routes have a byte order mark");
    QStringList expected;
    for (const QString &raw : QString::fromUtf8(bytes).split(QLatin1Char('\n'))) {
        const QString line = raw.trimmed();
        if (!line.isEmpty() && !line.startsWith(QLatin1Char('#')))
            expected << line;
    }
    QVERIFY2(expected.size() >= 7, "the shared routes are nearly empty");
    QCOMPARE(defaultExcludedRoutes(), expected);
    // None is a /0, which every excluded route of it would be refused for, and none is twice.
    for (const QString &route : expected) {
        QVERIFY2(!route.endsWith(QStringLiteral("/0")), qPrintable(route));
        QCOMPARE(expected.count(route), 1);
    }
}

void TestAppSettings::roundTrip() {
    AppSettings in;
    in.language = QStringLiteral("ru");
    in.theme_mode = QStringLiteral("light");
    in.minimize_to_tray = true;
    in.auto_connect_on_start = true;
    in.killswitch_enabled = true;
    in.killswitch_ports_from_config = true;
    in.domain_bypass_enabled = true;
    in.domain_bypass_rules = {QStringLiteral("github.com"), QStringLiteral("*.gov.ru")};
    in.excluded_routes = {QStringLiteral("10.0.0.0/8"), QStringLiteral("192.168.1.0/24")};
    in.hotkeys_enabled = false;
    in.hotkey_toggle = QStringLiteral("Ctrl+Alt+T");
    in.hotkey_connect = QStringLiteral("Ctrl+Alt+C");
    in.hotkey_disconnect = QStringLiteral("Ctrl+Alt+D");
    in.last_config_path = QStringLiteral("/tmp/configs/germany.toml");
    saveAppSettings(in);

    AppSettings out = loadAppSettings();
    QCOMPARE(out.language, in.language);
    QCOMPARE(out.theme_mode, in.theme_mode);
    QCOMPARE(out.minimize_to_tray, true);
    QCOMPARE(out.auto_connect_on_start, true);
    QCOMPARE(out.killswitch_enabled, true);
    QCOMPARE(out.killswitch_ports_from_config, true);
    QCOMPARE(out.domain_bypass_enabled, true);
    QCOMPARE(out.domain_bypass_rules, in.domain_bypass_rules);
    QCOMPARE(out.excluded_routes, in.excluded_routes);
    QCOMPARE(out.hotkeys_enabled, false);
    QCOMPARE(out.hotkey_toggle, in.hotkey_toggle);
    QCOMPARE(out.hotkey_connect, in.hotkey_connect);
    QCOMPARE(out.hotkey_disconnect, in.hotkey_disconnect);
    QCOMPARE(out.last_config_path, in.last_config_path);
}

void TestAppSettings::geoListsStayWithTheirProfile() {
    using namespace freetunnel;
    AppSettings in;
    in.profiles.insert("Work", {});
    in.geo_update_hours = 5;
    in.profile_geo_lists["Work"].append({"custom", "Work sites", "https://example.com/list.txt",
                                       GeoListKind::Sites, GeoDirection::Bypass, true});
    saveAppSettings(in);
    const auto out = loadAppSettings();
    QVERIFY(out.profile_geo_lists.value("Default").isEmpty());
    QCOMPARE(out.profile_geo_lists.value("Work").size(), 1);
    const auto list = out.profile_geo_lists.value("Work").first();
    QCOMPARE(list.source, QStringLiteral("https://example.com/list.txt"));
    QCOMPARE(list.direction, GeoDirection::Bypass);
    QVERIFY(list.enabled);
    QCOMPARE(out.geo_update_hours, 5);
    in.profiles.remove("Work");
    saveAppSettings(in);
    QVERIFY(!loadAppSettings().profile_geo_lists.contains("Work"));
}

void TestAppSettings::geoRefreshSettingMigratesAndValidates() {
    QSettings settings;
    settings.remove("geo/update_hours");
    settings.setValue("geo/auto_update", false);
    QCOMPARE(loadAppSettings().geo_update_hours, 0);
    settings.setValue("geo/auto_update", true);
    QCOMPARE(loadAppSettings().geo_update_hours, 24);
    for (int hours : {0, 1, 2, 5, 24}) {
        settings.setValue("geo/update_hours", hours);
        QCOMPARE(loadAppSettings().geo_update_hours, hours);
    }
    settings.setValue("geo/update_hours", -1);
    QCOMPARE(loadAppSettings().geo_update_hours, 24);
    settings.remove("geo");
}

void TestAppSettings::profilesPreserveOrder() {
    AppSettings in;
    // Names chosen so alphabetical order would differ from creation order.
    in.profiles = {{"Default", {}}, {"Work", {"intra.corp"}}, {"Alpha", {"a.com"}}};
    in.profile_order = {"Default", "Work", "Alpha"};
    in.active_profile = "Work";
    in.domain_bypass_rules = in.profiles.value("Work");
    saveAppSettings(in);

    AppSettings out = loadAppSettings();
    // Creation order preserved (not sorted to Alpha, Default, Work).
    QCOMPARE(out.profile_order, (QStringList{"Default", "Work", "Alpha"}));
    QCOMPARE(out.active_profile, QStringLiteral("Work"));
    QCOMPARE(out.profiles.value("Work"), (QStringList{"intra.corp"}));
    QCOMPARE(out.domain_bypass_rules, (QStringList{"intra.corp"}));
}

// Before 1.0.5 the log lived at /tmp/freetunnel.log, and the comment beside
// defaultLogPath() says why that had to change: a predictable, world-writable
// path lets another local user pre-create a symlink that the app then appends to
// and chmods 0600. The migration on load is the only thing that moves an upgrading
// user off it, and deleting it broke no test.
void TestAppSettings::theInsecureTmpLogPathIsMigratedOnLoad() {
    {
        QSettings s;
        s.setValue(QStringLiteral("logs/path"), QStringLiteral("/tmp/freetunnel.log"));
        s.sync();
    }
    const AppSettings loaded = loadAppSettings();
    QVERIFY2(loaded.log_path != QStringLiteral("/tmp/freetunnel.log"),
             "a profile written before 1.0.5 must not keep logging to the shared /tmp path");
    QVERIFY2(loaded.log_path.endsWith(QStringLiteral("freetunnel.log")),
             "the migration should move the log, not drop the setting");

    // A path the user chose themselves is theirs, and must survive untouched —
    // the migration is for one specific legacy default, not a general override.
    const QString chosen = m_dir.path() + QStringLiteral("/my-own.log");
    {
        QSettings s;
        s.setValue(QStringLiteral("logs/path"), chosen);
        s.sync();
    }
    QCOMPARE(loadAppSettings().log_path, chosen);
}

// Settings refuses an excluded route of every address now, and one saved before
// that is dropped when the settings load: kept, it went on taking all IPv4 or
// IPv6 traffic out of the tunnel while the window said Connected. The routes
// beside it, 0.0.0.0/8 among them, are left as they were.
void TestAppSettings::anExcludedRouteOfEveryAddressIsDroppedOnLoad() {
    {
        QSettings s;
        s.setValue(QStringLiteral("routing/excluded_routes"),
                   QStringList{QStringLiteral("10.0.0.0/8"), QStringLiteral("0.0.0.0/0"),
                               QStringLiteral("::/0"), QStringLiteral("0.0.0.0/8"),
                               QStringLiteral("192.168.0.0/00"), QStringLiteral("2001:db8::/32")});
        s.sync();
    }
    const auto restore = qScopeGuard([] { QSettings().remove(QStringLiteral("routing/excluded_routes")); });
    QCOMPARE(loadAppSettings().excluded_routes,
             (QStringList{QStringLiteral("10.0.0.0/8"), QStringLiteral("0.0.0.0/8"),
                          QStringLiteral("2001:db8::/32")}));
}

// These are the ranges the comment calls "should never be tunnelled". Asserting
// membership rather than the exact list keeps the test about the invariant: a
// range may be added, but losing one silently routes a whole private network
// into the tunnel, and dropping 10/8 from the defaults broke nothing.
void TestAppSettings::theDefaultExcludedRoutesCoverThePrivateRanges() {
    const QStringList routes = defaultExcludedRoutes();
    const QStringList mustHave{
        QStringLiteral("10.0.0.0/8"),      // RFC1918
        QStringLiteral("172.16.0.0/12"),   // RFC1918
        QStringLiteral("192.168.0.0/16"),  // RFC1918
        QStringLiteral("100.64.0.0/10"),   // CGNAT, RFC6598
        QStringLiteral("169.254.0.0/16"),  // link-local
    };
    // Loopback is deliberately NOT in this list and must not be added: 127/8 is
    // routed to the loopback interface by the OS, ahead of any default route a
    // tunnel installs, so it never reaches the tunnel to need excluding. My first
    // draft of this test asserted it was present and failed — the list was right.
    QVERIFY(!routes.contains(QStringLiteral("127.0.0.0/8")));
    for (const QString &range : mustHave) {
        QVERIFY2(routes.contains(range),
                 qPrintable(QStringLiteral("%1 must stay out of the tunnel").arg(range)));
    }
}

void TestAppSettings::hotkeysNobodyChoseAreTurnedOffOnce_data()
{
    QTest::addColumn<bool>("savedUnderOptIn");
    QTest::addColumn<QString>("toggle");
    QTest::addColumn<bool>("stillOn");
    // Before 1.2.1: on, as shipped, with the shipped combos. Nobody chose that.
    QTest::newRow("old store, shipped combos") << false << QStringLiteral("Ctrl+Shift+T") << false;
    // Before 1.2.1, with a combo someone set: they use them.
    QTest::newRow("old store, own combo") << false << QStringLiteral("Ctrl+Alt+1") << true;
    // Turned on since, even with the shipped combos: that is a choice.
    QTest::newRow("turned on since") << true << QStringLiteral("Ctrl+Shift+T") << true;
}

// Global hotkeys used to be on out of the box and took Ctrl+Shift+T, E and D
// from every browser and terminal. They are opt-in now, and an install that
// never touched them has to end up where a fresh one starts: off.
void TestAppSettings::hotkeysNobodyChoseAreTurnedOffOnce()
{
    QFETCH(bool, savedUnderOptIn);
    QFETCH(QString, toggle);
    QFETCH(bool, stillOn);
    {
        QSettings s;
        s.clear();
        s.setValue("hotkeys/enabled", true);
        s.setValue("hotkeys/toggle", toggle);
        s.setValue("hotkeys/connect", QStringLiteral("Ctrl+Shift+E"));
        s.setValue("hotkeys/disconnect", QStringLiteral("Ctrl+Shift+D"));
        if (savedUnderOptIn)
            s.setValue("hotkeys/opt_in", true);
    }
    const AppSettings loaded = loadAppSettings();
    QCOMPARE(loaded.hotkeys_enabled, stillOn);
    QCOMPARE(loaded.hotkey_toggle, toggle); // the combos themselves are kept

    // And once saved, an "on" the user sets afterwards stays on.
    AppSettings turnedOn = loaded;
    turnedOn.hotkeys_enabled = true;
    saveAppSettings(turnedOn);
    QCOMPARE(loadAppSettings().hotkeys_enabled, true);
    QSettings().clear();
}

void TestAppSettings::modeListsMigrateAndSurviveRestart() {
    for (const QString &mode : {QStringLiteral("general"), QStringLiteral("selective")}) {
        QSettings store;
        store.clear();
        store.setValue("bypass/mode", mode);
        store.setValue("bypass/profile_names", QStringList{"Default", "Work"});
        store.setValue("bypass/profile/Default", QStringList{"old.example"});
        store.setValue("bypass/profile/Work", QStringList{"10.20.0.0/16"});
        store.setValue("routing/app_rules", QStringList{"firefox"});
        auto settings = loadAppSettings();
        QCOMPARE(settings.domain_bypass_rules, QStringList{"old.example"});
        QCOMPARE(settings.app_rules, QStringList{"firefox"});
        settings.profile_geo_lists["Work"] = defaultGeoLists();
        const QString opposite = mode == "general" ? "selective" : "general";
        settings.setVpnMode(opposite);
        QVERIFY(settings.domain_bypass_rules.isEmpty());
        QVERIFY(settings.app_rules.isEmpty());
        QVERIFY(settings.profiles.value("Work").isEmpty());
        settings.profiles["Work"] = {"other.example"};
        settings.profile_app_rules["Work"] = {"curl"};
        saveAppSettings(settings);
        settings = loadAppSettings();
        QCOMPARE(settings.vpn_mode, opposite);
        QCOMPARE(settings.profiles.value("Work"), QStringList{"other.example"});
        settings.setVpnMode(mode);
        QCOMPARE(settings.domain_bypass_rules, QStringList{"old.example"});
        QCOMPARE(settings.profiles.value("Work"), QStringList{"10.20.0.0/16"});
        QCOMPARE(settings.profile_app_rules.value("Work"), QStringList{"firefox"});
        QCOMPARE(settings.profile_geo_lists.value("Work").size(), 2);
        QVERIFY(settings.profile_geo_lists.value("Work").first().direction == freetunnel::GeoDirection::Bypass);
        saveAppSettings(settings);
        settings = loadAppSettings();
        settings.setVpnMode(opposite);
        QCOMPARE(settings.profile_app_rules.value("Work"), QStringList{"curl"});
        store.clear();
    }
}

void TestAppSettings::upgrade_data() {
    QTest::addColumn<QString>("fixture");
    QTest::addColumn<bool>("legacy");
    // Retain the original migration case when newer releases add a second timer.
    QTest::newRow("before-connect-delay") << QFINDTESTDATA("fixtures/upgrade-1.3.5.ini") << true;
    if (qEnvironmentVariableIsSet("FT_PREVIOUS_SETTINGS")) {
        QTest::newRow("previous-stable") << qEnvironmentVariable("FT_PREVIOUS_SETTINGS") << false;
    }
}

void TestAppSettings::upgrade() {
    QFETCH(QString, fixture);
    QFETCH(bool, legacy);
    QVERIFY(QFile::exists(fixture));
    QSettings previous(fixture, QSettings::IniFormat);
    QSettings store;
    store.clear();
    const auto cleanup = qScopeGuard([&store] { store.clear(); });
    for (const auto &key : previous.allKeys()) store.setValue(key, previous.value(key));
    store.sync();
    if (legacy) QVERIFY(!store.contains("networks/connectDelaySeconds"));
    for (int pass = 0; pass < 2; ++pass) {
        auto cfg = loadAppSettings();
        QCOMPARE(cfg.language, QStringLiteral("ru"));
        QCOMPARE(cfg.theme_mode, QStringLiteral("light"));
        QVERIFY(cfg.dns_through_vpn);
        QVERIFY(cfg.networks.active && cfg.networks.through);
        QCOMPARE(cfg.networks.delaySeconds, 30);
        QCOMPARE(cfg.networks.connectDelaySeconds, 0);
        QVERIFY(cfg.networks.included.mobile);
        QCOMPARE(cfg.networks.included.patterns, QStringList{"Name-*"});
        QCOMPARE(cfg.networks.excluded.names, QStringList{"Home"});
        QCOMPARE(cfg.active_profile, QStringLiteral("Work"));
        QCOMPARE(cfg.config_profiles.value("sample.toml"), cfg.active_profile);
        QCOMPARE(cfg.vpn_mode, QStringLiteral("general"));
        QCOMPARE(cfg.domain_bypass_rules, (QStringList{"direct.example", "192.0.2.0/24"}));
        QCOMPARE(cfg.app_rules, QStringList{"browser"});
        cfg.setVpnMode(QStringLiteral("selective"));
        QCOMPARE(cfg.domain_bypass_rules, QStringList{"tunnel.example"});
        QCOMPARE(cfg.app_rules, QStringList{"editor"});
        cfg.setVpnMode(QStringLiteral("general"));
        QVERIFY(saveAppSettings(cfg));
    }
}

QTEST_MAIN(TestAppSettings)
#include "test_appsettings.moc"
