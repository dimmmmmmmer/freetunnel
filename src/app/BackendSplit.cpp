// cppcheck-suppress-file missingIncludeSystem
#include "app/Backend.h"
#include "core/TunRouting.h"

#include "core/AppRules.h"
#include "core/AppShortcut.h"
#include "core/InstalledApps.h"
#include "core/GeoListController.h"
#include "core/GeoRules.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QHostAddress>
#include <QPointer>
#include <QRegularExpression>
#include <QThreadPool>
#include <unordered_set>

#include "core/AppSettings.h"
#include "core/BypassRules.h"

#include <algorithm>
#include <iterator>
#include <utility>

void Backend::setSplitEnabled(bool v) {
    if (m_settings.domain_bypass_enabled == v) return;
    m_settings.domain_bypass_enabled = v;
    persistSettings(); applySplitRules(); reapplyIfConnected(); emit splitChanged();
}

// What addDomain() says about the rules it refused. A wildcard on an address is
// worth more than "not valid": the address itself is fine, so without the
// reason the refusal reads as a mistake of ours.
static QString refusedRulesMessage(const QStringList &refused) {
    const QString list = refused.join(QStringLiteral(", "));
    if (std::any_of(refused.cbegin(), refused.cend(), isWildcardAddressRule))
        return Backend::tr("Not a valid domain or subnet: %1. “*.” and a leading dot go only before "
                           "a domain name; enter an address or subnet without them.").arg(list);
    if (std::any_of(refused.cbegin(), refused.cend(), isEveryAddressRule))
        return Backend::tr("Not a valid domain or subnet: %1. A subnet ending in /0 is every address: "
                           "under “Bypass VPN” it would take all of its traffic out of the tunnel.")
                .arg(list);
    return Backend::tr("Not a valid domain or subnet: %1").arg(list);
}

bool Backend::addDomain(const QString &domain) {
    // Accept a whole list pasted at once: split on commas / whitespace / newlines.
    const QStringList tokens = domain.split(QRegularExpression(QStringLiteral("[\\s,;]+")),
                                            Qt::SkipEmptyParts);
    QStringList added;
    QStringList invalid;
    for (const QString &raw : tokens) {
        const QString d = raw.trimmed();
        if (d.isEmpty() || m_settings.domain_bypass_rules.contains(d) || added.contains(d))
            continue;
        if (!isValidBypassRule(d)) { invalid << d; continue; }
        added << d;
    }
    if (!invalid.isEmpty())
        emit errorOccurred(refusedRulesMessage(invalid));
    if (added.isEmpty())
        return false;
    m_settings.domain_bypass_rules << added;
    m_settings.profiles[m_settings.active_profile] = m_settings.domain_bypass_rules;
    applyProfileEdit();
    return true;
}
void Backend::removeDomain(int index) {
    if (index < 0 || index >= m_settings.domain_bypass_rules.size()) return;
    m_settings.domain_bypass_rules.removeAt(index);
    m_settings.profiles[m_settings.active_profile] = m_settings.domain_bypass_rules;
    applyProfileEdit();
}
void Backend::clearDomains() {
    if (m_settings.domain_bypass_rules.isEmpty()) return;
    m_settings.domain_bypass_rules.clear();
    m_settings.profiles[m_settings.active_profile] = m_settings.domain_bypass_rules;
    applyProfileEdit();
}

// ---------- excluded routes (subnets that bypass the tunnel) ----------

// The prefix length of an IP or CIDR subnet (IPv4/IPv6), a bare address being a
// full-length one; negative when it is neither or the /prefix is not sane.
static int subnetPrefix(const QString &r) {
    const int slash = r.indexOf(QLatin1Char('/'));
    const QString addr = slash >= 0 ? r.left(slash) : r;
    if (QHostAddress(addr).isNull())
        return -1;
    const int max = addr.contains(QLatin1Char(':')) ? 128 : 32;
    if (slash < 0)
        return max;
    bool ok = false; const int p = r.mid(slash + 1).toInt(&ok);
    return ok && p <= max ? p : -1;
}

// A /0 is a subnet, but it is every address of its kind: the core takes all of
// that traffic out of the tunnel, and the window goes on saying Connected. Nobody
// means that by an exclusion, so it is refused like a typo would be.
static bool isValidSubnet(const QString &r) { return subnetPrefix(r) > 0; }
static bool isEveryAddress(const QString &r) { return subnetPrefix(r) == 0; }

// What addExcludedRoute() says about the routes it refused, with the reason when
// one of them was a /0: written correctly, it would otherwise read as our mistake.
static QString refusedRoutesMessage(const QStringList &refused) {
    const QString list = refused.join(QStringLiteral(", "));
    if (std::any_of(refused.cbegin(), refused.cend(), isEveryAddress))
        return Backend::tr("Not a valid IP or subnet: %1. A subnet ending in /0 is every address, "
                           "so excluding it would take all of its traffic out of the tunnel.").arg(list);
    return Backend::tr("Not a valid IP or subnet: %1").arg(list);
}

bool Backend::addExcludedRoute(const QString &route) {
    // Accept a whole list pasted at once.
    const QStringList tokens = route.split(QRegularExpression(QStringLiteral("[\\s,;]+")),
                                           Qt::SkipEmptyParts);
    QStringList added;
    QStringList invalid;
    for (const QString &raw : tokens) {
        const QString r = raw.trimmed();
        if (r.isEmpty() || m_settings.excluded_routes.contains(r) || added.contains(r))
            continue;
        if (!isValidSubnet(r)) { invalid << r; continue; }
        added << r;
    }
    // Name what was refused. The field's placeholder already carries the example,
    // so the one thing this message can add is WHICH of a pasted list was wrong —
    // and that is exactly what the domain field next to it has always said.
    if (!invalid.isEmpty())
        emit errorOccurred(refusedRoutesMessage(invalid));
    if (added.isEmpty())
        return false;
    if (freetunnel::coversEitherAddressFamily(m_settings.excluded_routes + added)) {
        emit errorOccurred(tr("Excluded routes cover an entire address family."));
        return false;
    }
    m_settings.excluded_routes << added;
    persistSettings(); applySplitRules(); reapplyIfConnected(); emit splitChanged();
    return true;
}

void Backend::removeExcludedRoute(int index) {
    if (index < 0 || index >= m_settings.excluded_routes.size()) return;
    m_settings.excluded_routes.removeAt(index);
    persistSettings(); applySplitRules(); reapplyIfConnected(); emit splitChanged();
}

void Backend::clearExcludedRoutes() {
    if (m_settings.excluded_routes.isEmpty()) return;
    m_settings.excluded_routes.clear();
    persistSettings(); applySplitRules(); reapplyIfConnected(); emit splitChanged();
}

// Picking Discord, Slack or another program Squirrel installs from the list, or
// dropping its shortcut, used to store a rule for its updater, <root>\Update.exe,
// and none of the program's own connections ever matched it. Read at startup, such
// a rule becomes the rule for the program, where that program is still installed
// beside it, so nobody has to find the rule and add the program again.
void Backend::resolveSquirrelUpdaterRules() {
    const Qt::CaseSensitivity cs = freetunnel::appPathCaseSensitivity();
    bool changed = false;
    for (auto *profiles : {&m_settings.profile_app_rules, &m_settings.inactive_profile_app_rules}) {
        for (auto it = profiles->begin(); it != profiles->end(); ++it) {
            QStringList resolved;
            bool resolvedOne = false;
            for (const QString &rule : std::as_const(it.value())) {
                const QString program = freetunnel::squirrelProgramForUpdaterRule(rule);
                resolvedOne |= !program.isEmpty();
                const QString kept = program.isEmpty() ? rule : program;
                if (!resolved.contains(kept, cs))
                    resolved << kept; // the program may have been listed already
            }
            if (resolvedOne) {
                it.value() = resolved;
                changed = true;
            }
        }
    }
    if (!changed)
        return;
    m_settings.app_rules = m_settings.profile_app_rules.value(m_settings.active_profile);
    persistSettings();
}

bool Backend::addAppRule(const QString &rule) {
    // Unlike routes, a rule is NOT split on whitespace: program paths contain
    // spaces ("C:\\Program Files\\..."), and splitting one would turn a single
    // valid rule into several invalid ones. One rule per entry, pasted or picked.
    const QString norm = freetunnel::normalizedAppRule(rule);
    if (norm.isEmpty()) {
        emit errorOccurred(tr("Enter a program name (firefox) or the full path to one"));
        return false;
    }
    const Qt::CaseSensitivity cs = freetunnel::appPathCaseSensitivity();
    for (const QString &existing : std::as_const(m_settings.app_rules)) {
        if (existing.compare(norm, cs) == 0)
            return false; // already listed; silently, because re-adding is not an error
    }
    m_settings.app_rules << norm;
    m_settings.profile_app_rules[m_settings.active_profile] = m_settings.app_rules;
    applyProfileEdit();
    return true;
}

bool Backend::setAppRules(const QString &profile, const QString &mode, const QStringList &rules) {
    if (profile != m_settings.active_profile || mode != m_settings.vpn_mode) {
        emit errorOccurred(tr("The routing mode or profile changed. Open the application picker again."));
        return false;
    }
    QStringList normalized;
    for (const QString &rule : rules) {
        const QString parsed = freetunnel::normalizedAppRule(rule);
        // An old rule for another OS may be unusable here. Keep it as written
        // until removed; it must not prevent selecting an additional valid app.
        const QString norm = parsed.isEmpty() && m_settings.app_rules.contains(rule) ? rule : parsed;
        if (norm.isEmpty()) {
            emit errorOccurred(tr("Enter a program name (firefox) or the full path to one"));
            return false;
        }
        if (!normalized.contains(norm, freetunnel::appPathCaseSensitivity())) normalized << norm;
    }
    if (normalized == m_settings.app_rules) return true;
    m_settings.app_rules = normalized;
    m_settings.profile_app_rules[profile] = normalized;
    applyProfileEdit();
    return true;
}

QVariantList Backend::installedApplications() {
    // What the scan has found, which is nothing until it finishes; see
    // installedAppsReady. Scanned here, on the picker's first open, it froze the
    // window while Windows resolved every Start Menu shortcut, and a scan the
    // Split page had already started on a worker was done twice.
    //
    // Per-instance, not a function-local static: a static would be shared by
    // every Backend in the process — including two in one test run — and could
    // never be cleared, so installing a program would need a restart before the
    // picker could see it.
    startInstalledAppsScan();
    return m_installedApps;
}

void Backend::refreshInstalledApps() {
    // Reopen with the previous results while the worker looks for installs
    // and removals. A scan already started by Split can finish normally.
    if (!m_installedAppsScanned || m_installedAppsScanning) return;
    m_installedAppsScanned = false;
    startInstalledAppsScan();
    emit splitChanged();
}

void Backend::startInstalledAppsScan() {
    if (m_installedAppsScanned || m_installedAppsScanning) return;
    m_installedAppsScanning = true;
    QPointer<Backend> self(this);
    QThreadPool::globalInstance()->start([self]() {
        QVariantList rows;
        for (const freetunnel::InstalledApp &app : freetunnel::installedApplications()) {
            QVariantMap row;
            row[QStringLiteral("name")] = app.name;
            row[QStringLiteral("path")] = app.executablePath;
            rows.append(row);
        }
        // Back to the thread that owns the cache. Everything that reads or
        // writes m_installedApps happens there, which is what makes the absence
        // of a lock correct rather than lucky.
        //
        // Posted to the application, not to the Backend: testing a QPointer from
        // this thread and then handing the result to invokeMethod is a race with
        // the Backend being destroyed in between. The application outlives it,
        // and by the time the lambda runs it is on the thread where checking the
        // pointer means something.
        QMetaObject::invokeMethod(
                qApp,
                [self, rows]() {
                    if (self) self->adoptInstalledApps(rows);
                },
                Qt::QueuedConnection);
    });
}

// path -> the name the picker shows, keyed the way paths are compared on this
// platform. Built once when the list arrives rather than searched per rule per
// signal: appRuleLabels() is a property binding, so it is re-read on every
// splitChanged — a domain added, a mode flipped, a keystroke in the suggestion
// field — and a linear scan there is the whole list walked for each rule, every
// time, for an answer that cannot change until the list does.
static QString labelKey(const QString &path) {
    return freetunnel::appPathCaseSensitivity() == Qt::CaseSensitive ? path : path.toCaseFolded();
}

void Backend::indexInstalledApps() {
    m_installedAppNames.clear();
    m_installedAppNames.reserve(m_installedApps.size());
    for (const QVariant &entry : std::as_const(m_installedApps)) {
        const QVariantMap row = entry.toMap();
        m_installedAppNames.insert(labelKey(row.value(QStringLiteral("path")).toString()),
                                   row.value(QStringLiteral("name")).toString());
    }
}

void Backend::adoptInstalledApps(const QVariantList &apps) {
    m_installedAppsScanning = false;
    m_installedApps = apps;
    m_installedAppsScanned = true;
    indexInstalledApps();
    // The labels on the Split page are derived from this list, and until it
    // arrived they were showing the file name instead. It is also what tells the
    // picker, through installedAppsReady, that its list is in.
    emit splitChanged();
}

// What to call a rule when the list of installed applications has nothing to say
// about it — a program added by dropping its icon, or one uninstalled since.
static QString labelFromPath(const QString &rule) {
    // Inside a bundle, the bundle is the application: the executable is often
    // named something else entirely, and the bundle's own name is what both
    // Finder and our picker show.
    const QString bundle = freetunnel::appBundleOf(rule);
    if (!bundle.isEmpty())
        return QFileInfo(bundle).completeBaseName();
    const QString name = QFileInfo(QDir::fromNativeSeparators(rule)).fileName();
    return name.isEmpty() ? rule : name;
}

QStringList Backend::appRuleLabels() {
    startInstalledAppsScan();
    QStringList labels;
    labels.reserve(m_settings.app_rules.size());
    for (const QString &rule : std::as_const(m_settings.app_rules)) {
        const QString label = m_installedAppNames.value(labelKey(rule));
        labels << (label.isEmpty() ? labelFromPath(rule) : label);
    }
    return labels;
}

QVariantList Backend::matchingApplications(const QString &query, int limit) {
    startInstalledAppsScan();
    const QString needle = query.trimmed();
    if (needle.isEmpty() || limit <= 0) return {};
    QVariantList out;
    for (const QVariant &entry : std::as_const(m_installedApps)) {
        const QVariantMap row = entry.toMap();
        // The path as well as the name: someone who knows they want the copy in
        // /opt can say so, and it is the only way to tell two copies of one
        // program apart.
        if (!row.value(QStringLiteral("name")).toString().contains(needle, Qt::CaseInsensitive)
            && !row.value(QStringLiteral("path")).toString().contains(needle, Qt::CaseInsensitive))
            continue;
        out.append(row);
        if (out.size() >= limit) break;
    }
    return out;
}

QString Backend::applicationRuleFromPath(const QString &pathOrUrl) {
    const QString target = freetunnel::resolveApplicationTarget(pathOrUrl);
    if (target.isEmpty()) {
        // Said plainly, because the common case is a document or a folder landing
        // on the window by accident, and "invalid rule" would not explain that.
        emit errorOccurred(tr("That is not a program. Drop an application here, "
                              "or pick one with Choose…"));
    }
    return target;
}

bool Backend::addApplicationFromPath(const QString &pathOrUrl) {
    const QString target = applicationRuleFromPath(pathOrUrl);
    return !target.isEmpty() && addAppRule(target);
}

void Backend::removeAppRule(int index) {
    if (index < 0 || index >= m_settings.app_rules.size()) return;
    m_settings.app_rules.removeAt(index);
    m_settings.profile_app_rules[m_settings.active_profile] = m_settings.app_rules;
    applyProfileEdit();
}

void Backend::clearAppRules() {
    if (m_settings.app_rules.isEmpty()) return;
    m_settings.app_rules.clear();
    m_settings.profile_app_rules[m_settings.active_profile] = m_settings.app_rules;
    applyProfileEdit();
}

void Backend::restoreDefaultExcludedRoutes() {
    const QStringList defaults = defaultExcludedRoutes();
    if (m_settings.excluded_routes == defaults)
        return; // already the defaults — don't churn the tunnel for a no-op
    m_settings.excluded_routes = defaults;
    persistSettings(); applySplitRules(); reapplyIfConnected(); emit splitChanged();
}

void Backend::addRecommendedRussia() {
    QStringList rules = m_settings.domain_bypass_rules;
    int added = 0;
    for (const QString &d : recommendedRussiaDomains()) {
        if (!rules.contains(d)) { rules << d; ++added; }
    }
    if (added == 0)
        return;
    m_settings.domain_bypass_rules = rules;
    m_settings.profiles[m_settings.active_profile] = rules;
    applyProfileEdit();
}

// Live-apply a profile edit only when the edited profile is the one the active
// config actually uses — editing some other profile shouldn't reconnect.
void Backend::reapplyIfEditingActiveProfile() {
    if (m_settings.active_profile == activeConfigProfile())
        reapplyIfConnected();
}

// A rule added to or taken from the profile on the Split page. What leaks is the
// active config's profile, and a warning after each rule added to another one
// read as though the rule just added did not count.
void Backend::applyProfileEdit() {
    persistSettings();
    syncGeoLists();
    applySplitRules(/*warnOfLeak=*/m_settings.active_profile == activeConfigProfile());
    reapplyIfEditingActiveProfile();
    emit splitChanged();
}

// ---------- split-tunnel profiles ----------

const QStringList &Backend::profiles() const {
    return m_settings.profile_order; // creation order, Default first
}

// Selecting a profile only changes which one the Split page edits — it does not
// change what any config uses, so no re-apply.
void Backend::selectProfile(const QString &name) {
    if (!m_settings.profiles.contains(name) || m_settings.active_profile == name) return;
    m_settings.active_profile = name;
    m_settings.domain_bypass_rules = m_settings.profiles.value(name);
    m_settings.app_rules = m_settings.profile_app_rules.value(name);
    persistSettings(); emit splitChanged();
}

void Backend::addProfile(const QString &name) {
    const QString n = name.trimmed();
    if (n.isEmpty() || m_settings.profiles.contains(n)) return;
    // Nor one that differs only in case. A profile's name becomes the key it is
    // stored under, and on Windows that is a registry value name, where case is
    // not distinguishing: "Work" and "work" are written to the same place, the
    // second write wins, and after a restart both profiles hold the same domain
    // list — so a config silently gets rules the user assigned to the other one.
    // In "Through VPN" mode that is the set of destinations that go through the
    // tunnel. Refused on every platform, because settings travel between them
    // and because two names a person cannot tell apart is a trap of its own.
    for (auto it = m_settings.profiles.constBegin(); it != m_settings.profiles.constEnd(); ++it) {
        if (it.key().compare(n, Qt::CaseInsensitive) == 0) {
            emit errorOccurred(tr("A profile called “%1” already exists").arg(it.key()));
            return;
        }
    }
    m_settings.profiles.insert(n, {});
    m_settings.profile_app_rules.insert(n, {});
    m_settings.inactive_profiles.insert(n, {});
    m_settings.inactive_profile_app_rules.insert(n, {});
    m_settings.profile_geo_lists.insert(n, {});
    m_settings.profile_order << n;
    m_settings.active_profile = n; // edit the newly created profile
    m_settings.domain_bypass_rules.clear();
    m_settings.app_rules.clear();  // both mirrors, or the page shows the old profile's
    persistSettings(); emit splitChanged();
}

void Backend::removeProfile(const QString &name) {
    if (name == QLatin1String("Default") || !m_settings.profiles.contains(name)) return;
    const bool affectedActiveConfig = (activeConfigProfile() == name);
    m_settings.profiles.remove(name);
    m_settings.profile_app_rules.remove(name);
    m_settings.inactive_profiles.remove(name);
    m_settings.inactive_profile_app_rules.remove(name);
    m_settings.profile_geo_lists.remove(name);
    syncGeoLists();
    m_settings.profile_order.removeAll(name);
    // Any config that used this profile falls back to Default.
    for (auto it = m_settings.config_profiles.begin(); it != m_settings.config_profiles.end(); ++it)
        if (it.value() == name)
            it.value() = QStringLiteral("Default");
    if (m_settings.active_profile == name) {
        m_settings.active_profile = QStringLiteral("Default");
        m_settings.domain_bypass_rules = m_settings.profiles.value(QStringLiteral("Default"));
        m_settings.app_rules = m_settings.profile_app_rules.value(QStringLiteral("Default"));
    }
    persistSettings();
    if (affectedActiveConfig) { applySplitRules(); reapplyIfConnected(); }
    emit splitChanged();
    emit configChanged(); // a config's effective profile may have changed
}

// The split profile assigned to the active config (falls back to "Default" when
// unassigned or pointing at a deleted profile).
QString Backend::activeConfigProfile() const {
    const QString p = m_settings.config_profiles.value(m_activePath);
    if (p.isEmpty() || !m_settings.profiles.contains(p))
        return QStringLiteral("Default");
    return p;
}

// Push the active CONFIG's profile domain-bypass list to the core (C2). Applied
// on connect and whenever the relevant rules change. Does NOT reconnect on its
// own — callers decide whether the change warrants a live rebuild.
// Whether the core should actually be put in selective mode right now. Split out
// so the UI can ask the same question the tunnel does, instead of re-deriving it
// from the settings and drifting.
bool Backend::selectiveModeActive() const {
    return profileUsesSelectiveMode(activeConfigProfile());
}

bool Backend::profileUsesSelectiveMode(const QString &profile) const {
    if (!m_settings.domain_bypass_enabled || !geoRulesFit(profile)
            || m_settings.vpn_mode != QLatin1String("selective"))
        return false;
    // App rules count as rules. Without this, someone who sets up "Through VPN"
    // with applications and no domains would be told their configuration routes
    // nothing and be forced back to the full tunnel — while the app rules alone
    // are a complete and perfectly reasonable setup.
    //
    // Counted as the helper will count them, after sanitizedAppRules(), exactly
    // as the domains below are counted as the core will. Settings keep the rules
    // as written, so a list can hold only rules that match nothing — a Windows
    // path in settings carried to Linux, a hand edit — and the helper drops every
    // one. Counted raw, they kept the core in selective mode with nothing listed,
    // and everything left the tunnel without the fallback or its warning.
    const QStringList apps = m_settings.profile_app_rules.value(profile);
    if (!freetunnel::sanitizedAppRules(apps).isEmpty())
        return true;
    if (!coreBypassRules(m_settings.profiles.value(profile)).isEmpty()) return true;
    if (m_geoLists) {
        for (const auto &list : m_settings.profile_geo_lists.value(profile))
            if (list.enabled && list.direction == freetunnel::GeoDirection::ThroughVpn
                    && !m_geoLists->state(list).list.entries.empty()) return true;
    }
    return false;
}

// Build the same exact and suffix candidates as DomainFilter::match_domain.
// Do not look up the domain or turn a cached address into a hostname.
static std::unordered_set<std::string> domainKeys(const QString &input)
{
    auto typed = input.trimmed().toLower();
    if (typed.endsWith(QLatin1Char('.'))) typed.chop(1);
    const auto host = coreBypassRuleFor(typed);
    if (host.isEmpty() || host.startsWith(QLatin1Char('*')) || host.contains(QLatin1Char('/'))
            || typed.endsWith(QLatin1Char('.')) || !QHostAddress(host).isNull()) return {};
    const auto domain = host.toLower();
    auto name = domain.toStdString();
    if (name.starts_with("www.")) name.erase(0, 4);
    std::unordered_set<std::string> keys{name, "www." + name};
    if (domain.startsWith(QLatin1String("www."))) keys.insert("*." + name);
    for (auto pos = name.find('.'); pos != std::string::npos; pos = name.find('.', pos + 1))
        keys.insert("*" + name.substr(pos));
    return keys;
}

static bool matchesManualRule(const QString &rule, const QHostAddress &address,
                              const std::unordered_set<std::string> &keys)
{
    const auto normalized = coreBypassRuleFor(rule);
    if (address.isNull()) return keys.contains(normalized.toLower().toStdString());
    if (normalized.isEmpty()) return false;
    const auto subnet = QHostAddress::parseSubnet(normalized);
    return subnet.first.protocol() == address.protocol() && address.isInSubnet(subnet);
}

// Geo VPN rules win over geo bypass rules regardless of list order.
static QPair<bool, QString> matchingGeoRule(const freetunnel::GeoListController &cache,
                                            const QList<freetunnel::GeoListDefinition> &lists,
                                            const std::unordered_set<std::string> &keys, bool showPrefix)
{
    QString bypass;
    for (const auto &list : lists) {
        if (!list.enabled) continue;
        const auto &entries = cache.state(list).list.entries;
        const auto match = std::find_if(entries.begin(), entries.end(),
                                        [&keys](const auto &entry) { return keys.contains(entry); });
        if (match == entries.end()) continue;
        auto detail = list.name;
        if (showPrefix) detail += QLatin1Char('\n') + QString::fromStdString(*match);
        if (list.direction == freetunnel::GeoDirection::ThroughVpn) return {true, detail};
        if (bypass.isEmpty()) bypass = detail;
    }
    return {false, bypass};
}

QVariantMap Backend::checkRoute(const QString &input) const
{
    const auto typed = input.trimmed();
    if (typed.contains(QLatin1Char('%')) || typed.contains(QLatin1Char('/'))) return {};
    const QHostAddress address(typed);
    const auto keys = address.isNull() ? domainKeys(typed) : freetunnel::geoAddressKeys(typed);
    if (keys.empty()) return {};
    const auto result = [](bool vpn, const QString &reason, const QString &detail = QString{}) {
        return QVariantMap{{"vpn", vpn}, {"reason", reason}, {"detail", detail}};
    };
    if (!splitEnabled()) return result(true, QStringLiteral("off"));
    const auto &profile = activeProfile();
    if (!geoRulesFit(profile)) return result(true, QStringLiteral("limit"));
    const bool through = vpnMode() == QLatin1String("selective");
    for (const auto &rule : m_settings.profiles.value(profile)) {
        if (matchesManualRule(rule, address, keys))
            return result(through, QStringLiteral("manual"), rule);
    }
    if (m_geoLists) {
        const auto geo = matchingGeoRule(*m_geoLists, m_settings.profile_geo_lists.value(profile), keys, !address.isNull());
        if (!geo.second.isEmpty()) return result(geo.first, QStringLiteral("geo"), geo.second);
    }
    const bool full = !profileUsesSelectiveMode(profile);
    return result(full, through && full ? QStringLiteral("fallback") : QStringLiteral("default"));
}

bool Backend::selectiveModeWouldLeak() const {
    return m_settings.domain_bypass_enabled
            && m_settings.vpn_mode == QLatin1String("selective")
            && !selectiveModeActive();
}

void Backend::applySplitRules(bool warnOfLeak) {
    const bool on = m_settings.domain_bypass_enabled && geoRulesFit(activeConfigProfile());
    std::vector<std::string> ex;
    if (on) {
        const auto profile = activeConfigProfile();
        const auto coreDomains = coreBypassRules(m_settings.profiles.value(profile));
        const auto lists = m_settings.profile_geo_lists.value(profile);
        size_t geoCount = 0;
        if (m_geoLists) {
            for (const auto &list : lists)
                if (list.enabled) geoCount += m_geoLists->state(list).list.entries.size();
        }
        ex.reserve(static_cast<size_t>(coreDomains.size()) + geoCount);
        const char *manual = m_settings.vpn_mode == QLatin1String("selective") ? "@0:" : "@1:";
        for (const auto &domain : coreDomains)
            ex.emplace_back(geoCount ? manual + domain.toStdString() : domain.toStdString());
        if (geoCount) {
            for (const auto &list : lists) {
                if (!list.enabled) continue;
                const char *prefix = list.direction == freetunnel::GeoDirection::ThroughVpn ? "@2:" : "@3:";
                for (const auto &entry : m_geoLists->state(list).list.entries)
                    ex.emplace_back(prefix + entry);
            }
        }
    }
    // Gated on `on` exactly as the domain list is, and the reason is a leak.
    // Turning split tunnelling off sets the core to general mode, and in general
    // mode this list means "these programs LEAVE the tunnel". Pushing it anyway
    // meant a user who had set up "Through VPN — firefox" and then switched the
    // whole feature off, expecting everything to go through the VPN, got the
    // opposite for firefox: its traffic left the tunnel while the interface said
    // split tunnelling was disabled.
    //
    // From the CONFIG's profile, exactly like the domain list above, and not from
    // the one the Split page happens to be showing. Those differ whenever someone
    // edits a profile they are not connected on, and taking the edited one would
    // route the running tunnel by rules meant for a different config.
    const QStringList profileApps = m_settings.profile_app_rules.value(activeConfigProfile());
    std::vector<std::string> appRules;
    if (on) {
        appRules.reserve(static_cast<size_t>(profileApps.size()));
        std::transform(profileApps.cbegin(), profileApps.cend(),
                       std::back_inserter(appRules),
                       [](const QString &r) { return r.toStdString(); });
    }
    // "selective" routes ONLY the listed rules through the tunnel, so an empty list
    // routes nothing — every byte leaves in the clear while the UI still says
    // Connected. That is a VPN failing open, and it is easy to reach: a fresh
    // install has an empty Default profile, "Clear all" empties the active one, and
    // addProfile() creates an empty profile. Fall back to the full tunnel, which is
    // the safe direction, and let the caller tell the user why.
    //
    // One command for the rules, the mode and the programs. A running session
    // takes them live, and sent one by one they would route it, for a moment, by
    // a mix of old and new: the domain list of one with the mode of the other.
    m_client.setSplitRouting(std::move(ex), selectiveModeActive(), std::move(appRules));
    std::vector<std::string> routes;
    routes.reserve(static_cast<size_t>(m_settings.excluded_routes.size()));
    std::transform(m_settings.excluded_routes.cbegin(), m_settings.excluded_routes.cend(),
                    std::back_inserter(routes), [](const QString &r) { return r.toStdString(); });
    m_client.setExcludedRoutes(routes);

    // Warned from here rather than from each of the callers, so no future entry
    // point can forget it. It only fires in the misconfigured state, and every
    // caller is a moment the user just acted (toggled split, edited rules, changed
    // mode, switched config, connected), which is exactly when it is useful. An
    // edit to a profile the active config does not use passes warnOfLeak = false
    // (see applyProfileEdit()).
    if (warnOfLeak && selectiveModeWouldLeak()) {
        emit errorOccurred(tr("\"Through VPN\" has no rules that can be used, so nothing would be "
                              "routed through the tunnel. Keeping the full tunnel until you add a "
                              "rule that can be used."));
    }
}

// A manual server pick replaces the endpoint in the existing session. Changes
// to OS routes, the kill switch or its config ports still rebuild the listener.
// Neither path starts a VPN when the app is disconnected.
void Backend::reconnectActiveConfig(bool endpointOnly) {
    // A teardown already under way reconnects with whatever config is active
    // when it lands.
    if (m_activePath.isEmpty() || m_pendingReconnect)
        return;
    // Nothing has reached a running session yet: the password is still being
    // read, or the connect waits for the helper to start (and for its password
    // prompt). Read again for the config that is active now; the waiting connect
    // goes out with it. A second pick made here used to be dropped, the tunnel
    // coming up on the first while every label named the second, and tearing the
    // attempt down instead closed the password prompt and opened another.
    if (m_awaitingToml || (m_connecting && !m_connected && !m_client.helperReady())) {
        logConnectAttempt();
        buildConnectTomlAsync();
        return;
    }
    if (!m_connected && !m_connecting && !m_client.sessionActive())
        return;
    if (endpointOnly && m_client.helperReady()) {
        m_reapplying = false;
        startConnectAttempt();
        return;
    }
    m_reapplying = true;
    m_connecting = false;
    m_pendingReconnect = true;
    emit stateChanged(); // reflect the cleared "Connecting…" right away
    m_client.disconnectVpn();
    // Reconnect once the old session has actually reached Disconnected (driven
    // from onVpnClientStateChanged), not after a fixed delay that could fire
    // mid-teardown and leave the previous tunnel up. The timer is only a safety
    // net for a Disconnected event that never arrives — and only for THIS
    // teardown. An earlier rebuild's net, still counting down, used to find the
    // pending flag a later rebuild had set and connect while that teardown was
    // still under way; its Disconnected then landed on a switch no longer marked
    // as one, and the UI read "Off" in the middle of it.
    const quint64 reconnectGen = ++m_reconnectGen;
    QTimer::singleShot(5000, this, [this, reconnectGen]() {
        if (reconnectGen == m_reconnectGen)
            firePendingReconnect();
    });
}

void Backend::firePendingReconnect() {
    if (!m_pendingReconnect)
        return;
    m_pendingReconnect = false;
    // Don't resurrect a tunnel while the app is shutting down.
    if (m_quitting || m_activePath.isEmpty()) {
        // No connect attempt means no Connected/Error to clear the guard later
        // (clearReapplyingIfDone), so drop it here rather than latch it forever.
        m_reapplying = false;
        emit stateChanged();
        return;
    }
    startConnectAttempt();
}

void Backend::reapplyIfConnected() {
    // The excluded routes and the kill switch (with whether the config's own
    // ports may pass it) are sent with a connect. Before one reaches a running
    // helper (the credential read, the teardown of a switch, a helper still
    // starting) the edit goes out with it. After that the session holds its own
    // copy and only a rebuild applies the edit — connected or still connecting.
    // Waiting for Connected used to leave an edit made while connecting on screen
    // and out of the tunnel until a manual reconnect.
    if (m_inConnect || m_awaitingToml || m_pendingReconnect)
        return;
    if (!m_connected && !m_client.helperReady())
        return;
    // But only an edit to one of those needs a new session. Everything else
    // on the Split tunnelling page (address rules, program rules, the mode, the
    // switch itself) has already gone out in applySplitRules(), and the helper
    // hands it to the running session, or to one still being built once it is.
    // A rebuild for one of them only dropped every open connection — and, with
    // the kill switch on, the traffic block for as long as the rebuild took.
    if (!m_client.sessionSettingsChanged())
        return;
    reconnectActiveConfig();
}

void Backend::setVpnMode(const QString &mode) {
    // Only two modes exist, and this value is persisted and read back at startup —
    // storing an unrecognised string would survive restarts and silently behave as
    // "general" while the UI showed something else.
    const QString normalized = mode == QLatin1String("selective")
            ? QStringLiteral("selective")
            : QStringLiteral("general");
    if (m_settings.vpn_mode == normalized) return;
    m_settings.setVpnMode(normalized);
    // Mode binds when the tunnel is built, exactly like the other split settings —
    // without the reapply, flipping general↔selective while connected changed
    // nothing until the user reconnected by hand.
    persistSettings();
    applySplitRules();
    reapplyIfConnected();
    emit splitChanged();
}
