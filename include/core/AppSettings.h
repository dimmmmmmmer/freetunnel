// cppcheck-suppress-file missingIncludeSystem
#pragma once

#include <QString>
#include <QStringList>
#include <QMap>
#include <QList>
#include "GeoRules.h"
#include "NetworkRules.h"

struct AppSettings {
    QString log_path = "";
    bool logging_enabled = true;
    bool verbose_logs = false; // run the VPN core at info level (debug); else warn
    QString theme_mode = "dark";
    QString language = "en";
    bool auto_connect_on_start = false;
    freetunnel::NetworkRules networks;
    // Whether the window's ✕ hides it to the tray instead of minimising it to the
    // taskbar. Windows alone: Linux already hides to the tray on close, and macOS
    // hides from its own red button.
    bool minimize_to_tray = false;
    bool dns_through_vpn = false;
    bool stun_through_vpn = false;
    bool killswitch_enabled = true;
    // Whether the VPN config's own killswitch_allow_ports reach the core: the
    // ports the Windows kill switch lets through. Off, the helper drops them like
    // the other keys a config must not choose for root (qt_trusttunnel_client.cpp);
    // on, the user has said the config is theirs to decide that with.
    bool killswitch_ports_from_config = false;

    // Domain bypass rules: domains matching these patterns skip the VPN tunnel.
    // Supports wildcards: *.example.com, exact: example.com. domain_bypass_rules
    // mirrors the active profile's list (this is what the core consumes).
    bool domain_bypass_enabled = true;
    QStringList domain_bypass_rules;
    // "general" = route everything except the rules (bypass); "selective" =
    // route only the rules through the VPN. Maps to the core's vpn_mode.
    QString vpn_mode = "general";

    // Excluded routes: IP/CIDR subnets that bypass the tunnel at the routing
    // level (the core's excluded_routes), independent of the domain rules above.
    QStringList excluded_routes;
    // Per-application split tunnelling. Read the same way as the domain rules:
    // in general mode these programs leave the tunnel, in "Through VPN" mode they
    // are the only ones that enter it. Each entry is an absolute path or a bare
    // executable name (see core/AppRules.h).
    //
    // This is the ACTIVE profile's list, mirrored out of profile_app_rules the
    // same way domain_bypass_rules is mirrored out of profiles.
    QStringList app_rules;

    // Split-tunnel profiles: named sets of rules. active_profile is the profile
    // currently being *edited* on the Split page; its rules mirror into
    // domain_bypass_rules and app_rules above. profile_order preserves creation
    // order.
    //
    // Both maps are keyed by profile name and are kept in step: every name in
    // `profiles` has an entry here, created empty with the profile and removed
    // with it.
    QString active_profile = "Default";
    QMap<QString, QStringList> profiles{{"Default", {}}};
    QMap<QString, QStringList> profile_app_rules{{"Default", {}}};
    // The other mode keeps its own manual lists. Switching swaps both maps
    // together; profiles/app_rules above always describe vpn_mode.
    QMap<QString, QStringList> inactive_profiles{{"Default", {}}};
    QMap<QString, QStringList> inactive_profile_app_rules{{"Default", {}}};
    void setVpnMode(const QString &mode);
    QStringList profile_order{"Default"};
    // Lists belong to the same routing profile as its manual domain/app rules.
    // A fresh Default starts with Russian sites and IP addresses bypassing VPN.
    // Existing profiles retain their saved lists, including an empty selection.
    QMap<QString, QList<freetunnel::GeoListDefinition>> profile_geo_lists;
    int geo_update_hours = 24;
    // Which split profile each config uses (config path -> profile name). A
    // config not listed (or pointing at a deleted profile) uses "Default".
    QMap<QString, QString> config_profiles;

    // Global system hotkeys (portable key sequences, e.g. "Ctrl+Alt+T").
    // Empty string = unbound. hotkeys_enabled is the master switch, and it is
    // off until the user turns it on: a global hotkey takes its combo away from
    // every other application, and these ones are reopen-closed-tab and friends
    // in every browser and terminal.
    bool hotkeys_enabled = false;
    QString hotkey_toggle = "Ctrl+Shift+T";
    QString hotkey_connect = "Ctrl+Shift+E";
    QString hotkey_disconnect = "Ctrl+Shift+D";

    // Last used config
    QString last_config_path = "";

    // Linked configurations refresh after explicit consent to their source.
    bool subscriptions_enabled = true;
};

AppSettings loadAppSettings();
bool saveAppSettings(const AppSettings &cfg);

// Private/special-use IPv4 ranges that should bypass the tunnel by default.
QStringList defaultExcludedRoutes();
// Built-in "Recommended for Russia" domain bypass set.
QStringList recommendedRussiaDomains();
QList<freetunnel::GeoListDefinition> defaultGeoLists();
