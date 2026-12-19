// cppcheck-suppress-file missingIncludeSystem
#include "AppSettings.h"

#include <utility>

#include <QSettings>
#include <QStandardPaths>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include "core/BypassRules.h"

static QString defaultLogPath() {
    // Keep the log in the per-user app data dir (owner-only). A predictable,
    // world-writable path like /tmp/freetunnel.log lets another local user
    // pre-create a symlink that we'd then append to (and chmod 0600).
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/freetunnel.log";
}

// The pre-1.0.5 default on macOS/Linux. Migrated to defaultLogPath() on load.
static QString legacyTmpLogPath() {
    return QStringLiteral("/tmp/freetunnel.log");
}

QStringList defaultExcludedRoutes() {
    // Private / special-use IPv4 ranges that should never be tunnelled
    // (RFC1918 / CGNAT / link-local / etc.). They are in
    // data/split/default-excluded-routes.txt, one file for this and the Android
    // app, and cmake/SharedData.cmake turns that into the include file below.
    return {
#include "default_excluded_routes.inc"
    };
}

// A route of every address of its kind, such as 0.0.0.0/0 or ::/0. Excluded, it
// takes all of that traffic out of the tunnel while the window says Connected,
// and Settings refuses one (Backend::addExcludedRoute). One saved by an earlier
// version is dropped on load, as domain rules the core cannot use are: applied it
// is a VPN failing open, and listed but not applied it would read as an
// exclusion still in force. The prefix is read as subnetPrefix() in
// BackendSplit.cpp reads it, and as the Split page's address rules are.
static bool isEveryAddressRoute(const QString &route) {
    return isEveryAddressRule(route);
}

QStringList recommendedRussiaDomains() {
    // RU services that TrustTunnel's DOMAIN_FILTER accepts (no TLD-only *.ru / .ru).
    // They are in data/split/recommended-russia.txt, one file for this and the Android
    // app, and cmake/SharedData.cmake turns that into the include file below.
    return sanitizedBypassRules({
#include "recommended_russia.inc"
    });
}

QList<freetunnel::GeoListDefinition> defaultGeoLists()
{
    const QByteArray presets{
#include "geo_presets_json.inc"
    };
    QList<freetunnel::GeoListDefinition> lists;
    for (const auto &value : QJsonDocument::fromJson(presets).array()) {
        const auto row = value.toObject();
        const QString id = row.value("id").toString();
        if (id != QStringLiteral("ru-sites") && id != QStringLiteral("ru-ips")) continue;
        lists.append({id, row.value("name").toString(), row.value("source").toString(),
                      id == QStringLiteral("ru-ips") ? freetunnel::GeoListKind::Ips : freetunnel::GeoListKind::Sites,
                      freetunnel::GeoDirection::Bypass, true});
    }
    return lists;
}

static QStringList domainsForProfileName(const QSettings &s, const QString &n,
                                         const QStringList &names, const QStringList &legacy)
{
    const QString key = QStringLiteral("bypass/profile/") + n;
    if (s.contains(key))
        return s.value(key).toStringList();
    if (n == QStringLiteral("Default")) {
        if (!legacy.isEmpty() && names == QStringList{QStringLiteral("Default")})
            return legacy;
        return s.allKeys().isEmpty() ? QStringList{} : recommendedRussiaDomains();
    }
    return {};
}

static void loadProfileMap(const QSettings &s, AppSettings &out)
{
    const QStringList names = s.value("bypass/profile_names", QStringList{"Default"}).toStringList();
    const QStringList legacy = s.value("bypass/rules", QStringList{}).toStringList();
    out.profiles.clear();
    for (const QString &n : names)
        out.profiles.insert(n, sanitizedBypassRules(domainsForProfileName(s, n, names, legacy)));
    if (out.profiles.isEmpty())
        out.profiles.insert(QStringLiteral("Default"), s.allKeys().isEmpty() ? QStringList{} : recommendedRussiaDomains());
    if (!legacy.isEmpty() && out.profiles.value(QStringLiteral("Default")).isEmpty()
            && names == QStringList{QStringLiteral("Default")})
        out.profiles[QStringLiteral("Default")] = sanitizedBypassRules(legacy);
}

static QStringList mergedProfileOrder(const QSettings &s, const QStringList &names,
                                      const AppSettings &out)
{
    QStringList order;
    for (const QString &n : s.value("bypass/profile_order", names).toStringList()) {
        if (out.profiles.contains(n) && !order.contains(n))
            order << n;
    }
    for (const QString &n : names) {
        if (!order.contains(n))
            order << n;
    }
    if (!order.contains(QStringLiteral("Default")))
        order.prepend(QStringLiteral("Default"));
    return order;
}

static void loadConfigProfileAssignments(const QSettings &s, AppSettings &out)
{
    const QVariantMap cp = s.value("bypass/config_profiles").toMap();
    for (auto it = cp.constBegin(); it != cp.constEnd(); ++it)
        out.config_profiles.insert(it.key(), it.value().toString());
}

static void loadProfileAppRules(const QSettings &s, AppSettings &out)
{
    // Before 1.2.0 there was one application list for the whole program, under
    // routing/app_rules, and it applied whichever profile you were on. Moving it
    // into the profiles must not read as "my rules are gone", so until the first
    // save in the new shape that one list becomes the starting list of every
    // profile — which is exactly the behaviour it used to have.
    //
    // The marker is what makes the seeding one-time. Without it a profile whose
    // application list the user had deliberately emptied would be refilled from
    // the old key on every launch.
    const bool seeded = s.value("bypass/profile_apps_seeded", false).toBool();
    const QStringList legacy = s.value("routing/app_rules").toStringList();
    out.profile_app_rules.clear();
    for (auto it = out.profiles.constBegin(); it != out.profiles.constEnd(); ++it) {
        const QStringList rules = seeded
                ? s.value(QStringLiteral("bypass/profile_apps/") + it.key()).toStringList()
                : legacy;
        // Stored as written, the way the single list was: validation happens
        // where a rule is added, and re-deriving it here would drag the whole
        // AppRules unit into every target that only wants to read settings.
        out.profile_app_rules.insert(it.key(), rules);
    }
}

static void loadProfileOrderAndAssignments(const QSettings &s, AppSettings &out)
{
    out.active_profile = s.value("bypass/active_profile", QStringLiteral("Default")).toString();
    if (!out.profiles.contains(out.active_profile))
        out.active_profile = out.profiles.firstKey();
    out.domain_bypass_rules = out.profiles.value(out.active_profile);
    out.app_rules = out.profile_app_rules.value(out.active_profile);

    const QStringList names = out.profiles.keys();
    out.profile_order = mergedProfileOrder(s, names, out);
    loadConfigProfileAssignments(s, out);
}

static int loadGeoUpdateHours(const QSettings &s)
{
    const int hours = s.value("geo/update_hours", s.value("geo/auto_update", true).toBool() ? 24 : 0).toInt();
    return (hours == 0 || hours == 1 || hours == 2 || hours == 5 || hours == 24) ? hours : 24;
}

static void loadProfileGeoLists(const QSettings &s, AppSettings &out)
{
    out.geo_update_hours = loadGeoUpdateHours(s);
    // Existing profiles, including deliberately empty lists, keep their routing.
    const bool fresh = s.allKeys().isEmpty();
    for (auto profile = out.profiles.cbegin(); profile != out.profiles.cend(); ++profile) {
        QList<freetunnel::GeoListDefinition> lists;
        QStringList ids;
        for (const QVariant &value : s.value("geo/profiles/" + profile.key()).toList()) {
            const auto row = value.toMap();
            const QString id = row.value("id").toString();
            const QString kind = row.value("kind").toString();
            const QString direction = row.value("direction").toString();
            if (id.isEmpty() || ids.contains(id)
                    || (kind != "sites" && kind != "ips")
                    || (direction != "vpn" && direction != "bypass"))
                continue;
            ids.append(id);
            lists.append({id, row.value("name").toString(), row.value("source").toString(),
                          kind == "ips" ? freetunnel::GeoListKind::Ips : freetunnel::GeoListKind::Sites,
                          direction == "bypass" ? freetunnel::GeoDirection::Bypass : freetunnel::GeoDirection::ThroughVpn,
                          row.value("enabled", false).toBool()});
        }
        if (fresh && profile.key() == QStringLiteral("Default")) lists = defaultGeoLists();
        out.profile_geo_lists.insert(profile.key(), lists);
    }
}

static void saveProfileGeoLists(QSettings &s, const AppSettings &cfg)
{
    s.setValue("geo/update_hours", cfg.geo_update_hours);
    s.remove("geo/auto_update");
    s.remove("geo/profiles");
    for (auto profile = cfg.profiles.cbegin(); profile != cfg.profiles.cend(); ++profile) {
        QVariantList rows;
        for (const auto &list : cfg.profile_geo_lists.value(profile.key())) {
            rows.append(QVariantMap{{"id", list.id}, {"name", list.name}, {"source", list.source},
                    {"kind", list.kind == freetunnel::GeoListKind::Ips ? "ips" : "sites"},
                    {"direction", list.direction == freetunnel::GeoDirection::Bypass ? "bypass" : "vpn"},
                    {"enabled", list.enabled}});
        }
        s.setValue("geo/profiles/" + profile.key(), rows);
    }
}

static void loadBypassProfiles(const QSettings &s, AppSettings &out)
{
    loadProfileMap(s, out);
    loadProfileAppRules(s, out);
    loadProfileGeoLists(s, out);
    for (auto it = out.profiles.cbegin(); it != out.profiles.cend(); ++it) {
        // Pre-1.3 stores belong to the mode they were saved with. The other
        // mode starts empty, including after a deliberately emptied list.
        out.inactive_profiles.insert(it.key(), s.value("bypass/inactive_profile/" + it.key()).toStringList());
        out.inactive_profile_app_rules.insert(it.key(), s.value("bypass/inactive_profile_apps/" + it.key()).toStringList());
    }
    loadProfileOrderAndAssignments(s, out);
}

static void loadHotkeys(const QSettings &s, AppSettings &out)
{
    const AppSettings shipped;
    out.hotkey_toggle = s.value("hotkeys/toggle", shipped.hotkey_toggle).toString();
    out.hotkey_connect = s.value("hotkeys/connect", shipped.hotkey_connect).toString();
    out.hotkey_disconnect = s.value("hotkeys/disconnect", shipped.hotkey_disconnect).toString();
    // Until 1.2.1 global hotkeys were on out of the box, and Ctrl+Shift+T, E and
    // D stopped reaching every browser and terminal. They are opt-in now. A store
    // saved before that keeps its "on" only where someone chose it, which shows
    // as a combo changed from the shipped ones; all three untouched means nobody
    // did. The marker makes this one-time: an "on" saved since is a choice.
    const bool chosenUnderOptIn = s.value("hotkeys/opt_in", false).toBool();
    const bool untouched = out.hotkey_toggle == shipped.hotkey_toggle
            && out.hotkey_connect == shipped.hotkey_connect
            && out.hotkey_disconnect == shipped.hotkey_disconnect;
    out.hotkeys_enabled = s.value("hotkeys/enabled", shipped.hotkeys_enabled).toBool()
            && (chosenUnderOptIn || !untouched);
}

AppSettings loadAppSettings() {
    // Uses QCoreApplication's organization/application name (set to "FreeTunnel"
    // in main()), so tests can redirect the store to an isolated domain.
    QSettings s;
    AppSettings out;
    out.log_path = s.value("logs/path", defaultLogPath()).toString();
    out.logging_enabled = s.value("logs/enabled", true).toBool();
    out.verbose_logs = s.value("logs/verbose", false).toBool();
    // Migrate the old insecure /tmp default to the per-user app data dir.
    if (out.log_path == legacyTmpLogPath())
        out.log_path = defaultLogPath();
    out.theme_mode = s.value("ui/theme_mode", "dark").toString();
    out.language = s.value("ui/language", "en").toString();
    out.minimize_to_tray = s.value("ui/minimize_to_tray", false).toBool();
    out.auto_connect_on_start = s.value("vpn/auto_connect_on_start", false).toBool();
    out.networks.active = s.value("networks/enabled", false).toBool();
    out.networks.connectDelaySeconds = freetunnel::networkDelay(s.value("networks/connectDelaySeconds", 0).toInt(), 0);
    out.networks.delaySeconds = freetunnel::networkDelay(s.value("networks/delaySeconds", 10).toInt());
    out.networks.through = s.value("networks/through", false).toBool();
    const auto selection = [&s](const QString &prefix) {
        return freetunnel::NetworkSelection{s.value(prefix + "wifi").toBool(),
                s.value(prefix + "mobile").toBool(), s.value(prefix + "ethernet").toBool(),
                s.value(prefix + "names").toStringList(), s.value(prefix + "patterns").toStringList()};
    };
    out.networks.excluded = selection(QStringLiteral("networks/excluded/"));
    out.networks.included = selection(QStringLiteral("networks/included/"));
    out.dns_through_vpn = s.value("vpn/dns_through_vpn", false).toBool();
    out.stun_through_vpn = s.value("vpn/stun_through_vpn", false).toBool();
    out.killswitch_enabled = s.value("vpn/killswitch_enabled", true).toBool();
    out.killswitch_ports_from_config = s.value("vpn/killswitch_ports_from_config", false).toBool();
    out.domain_bypass_enabled = s.value("bypass/enabled", true).toBool();
    out.vpn_mode = s.value("bypass/mode").toString() == QLatin1String("selective")
            ? QStringLiteral("selective") : QStringLiteral("general");
    out.excluded_routes = s.value("routing/excluded_routes", defaultExcludedRoutes()).toStringList();
    out.excluded_routes.removeIf(isEveryAddressRoute);
    loadBypassProfiles(s, out); // and, inside it, the per-profile application lists
    loadHotkeys(s, out);
    out.last_config_path = s.value("vpn/last_config_path", "").toString();
    out.subscriptions_enabled = s.value("subscriptions/enabled", true).toBool();
    if (out.log_path.isEmpty()) {
        out.log_path = defaultLogPath();
    }
    return out;
}

bool saveAppSettings(const AppSettings &cfg) {
    QSettings s;
    s.setValue("logs/path", cfg.log_path);
    s.setValue("logs/enabled", cfg.logging_enabled);
    s.setValue("logs/verbose", cfg.verbose_logs);
    s.setValue("ui/theme_mode", cfg.theme_mode);
    s.setValue("ui/language", cfg.language);
    s.setValue("ui/minimize_to_tray", cfg.minimize_to_tray);
    s.setValue("vpn/auto_connect_on_start", cfg.auto_connect_on_start);
    s.setValue("networks/enabled", cfg.networks.active);
    s.setValue("networks/connectDelaySeconds", cfg.networks.connectDelaySeconds);
    s.setValue("networks/delaySeconds", cfg.networks.delaySeconds);
    s.setValue("networks/through", cfg.networks.through);
    const auto selection = [&s](const QString &prefix, const freetunnel::NetworkSelection &list) {
        s.setValue(prefix + "wifi", list.wifi);
        s.setValue(prefix + "mobile", list.mobile);
        s.setValue(prefix + "ethernet", list.ethernet);
        s.setValue(prefix + "names", list.names);
        s.setValue(prefix + "patterns", list.patterns);
    };
    selection(QStringLiteral("networks/excluded/"), cfg.networks.excluded);
    selection(QStringLiteral("networks/included/"), cfg.networks.included);
    s.setValue("vpn/dns_through_vpn", cfg.dns_through_vpn);
    s.setValue("vpn/stun_through_vpn", cfg.stun_through_vpn);
    s.setValue("vpn/killswitch_enabled", cfg.killswitch_enabled);
    s.setValue("vpn/killswitch_ports_from_config", cfg.killswitch_ports_from_config);
    s.setValue("bypass/enabled", cfg.domain_bypass_enabled);
    s.setValue("bypass/mode", cfg.vpn_mode);
    s.setValue("routing/excluded_routes", cfg.excluded_routes);
    s.setValue("bypass/rules", cfg.domain_bypass_rules); // active mirror (core)
    s.setValue("bypass/active_profile", cfg.active_profile);
    s.setValue("bypass/profile_names", QStringList(cfg.profiles.keys()));
    s.setValue("bypass/profile_order", cfg.profile_order);
    s.remove("bypass/profile"); // drop stale per-profile entries, then rewrite
    for (auto it = cfg.profiles.constBegin(); it != cfg.profiles.constEnd(); ++it)
        s.setValue("bypass/profile/" + it.key(), it.value());
    s.remove("bypass/profile_apps");
    for (auto it = cfg.profile_app_rules.constBegin(); it != cfg.profile_app_rules.constEnd(); ++it)
        s.setValue("bypass/profile_apps/" + it.key(), it.value());
    s.remove("bypass/inactive_profile");
    s.remove("bypass/inactive_profile_apps");
    for (auto it = cfg.profiles.cbegin(); it != cfg.profiles.cend(); ++it) {
        s.setValue("bypass/inactive_profile/" + it.key(), cfg.inactive_profiles.value(it.key()));
        s.setValue("bypass/inactive_profile_apps/" + it.key(), cfg.inactive_profile_app_rules.value(it.key()));
    }
    // Set after the lists are written, so a save interrupted half way leaves the
    // pre-1.2.0 key still authoritative rather than an empty list looking final.
    s.setValue("bypass/profile_apps_seeded", true);
    s.remove("routing/app_rules"); // the one global list, now split across profiles
    QVariantMap cp;
    for (auto it = cfg.config_profiles.constBegin(); it != cfg.config_profiles.constEnd(); ++it)
        cp.insert(it.key(), it.value());
    s.setValue("bypass/config_profiles", cp);
    saveProfileGeoLists(s, cfg);
    s.setValue("hotkeys/enabled", cfg.hotkeys_enabled);
    s.setValue("hotkeys/opt_in", true); // see loadHotkeys()
    s.setValue("hotkeys/toggle", cfg.hotkey_toggle);
    s.setValue("hotkeys/connect", cfg.hotkey_connect);
    s.setValue("hotkeys/disconnect", cfg.hotkey_disconnect);
    s.setValue("vpn/last_config_path", cfg.last_config_path);
    s.setValue("subscriptions/enabled", cfg.subscriptions_enabled);
    s.sync();
    return s.status() == QSettings::NoError;
}

void AppSettings::setVpnMode(const QString &mode) {
    const QString normalized = mode == QLatin1String("selective")
            ? QStringLiteral("selective") : QStringLiteral("general");
    if (vpn_mode == normalized) return;
    // Profiles have the same names in both modes, even in a legacy/in-memory
    // store which has not yet created the inactive lists.
    QMap<QString, QStringList> nextDomains;
    QMap<QString, QStringList> nextApps;
    for (auto it = profiles.cbegin(); it != profiles.cend(); ++it) {
        nextDomains.insert(it.key(), inactive_profiles.value(it.key()));
        nextApps.insert(it.key(), inactive_profile_app_rules.value(it.key()));
    }
    inactive_profiles = std::move(profiles);
    inactive_profile_app_rules = std::move(profile_app_rules);
    profiles = std::move(nextDomains);
    profile_app_rules = std::move(nextApps);
    vpn_mode = normalized;
    domain_bypass_rules = profiles.value(active_profile);
    app_rules = profile_app_rules.value(active_profile);
}
