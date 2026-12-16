#include "app/Backend.h"

#include <algorithm>
#include <utility>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QUuid>

#include "core/AppRules.h"
#include "core/AppUiUtils.h"
#include "core/BypassRules.h"

namespace {
constexpr int kMaxName = 16;
constexpr auto kFormat = "freetunnel-profile";
#if defined(Q_OS_WIN)
constexpr auto kPlatform = "windows";
#elif defined(Q_OS_MACOS)
constexpr auto kPlatform = "macos";
#else
constexpr auto kPlatform = "linux";
#endif

bool validText(const QString &value)
{
    return !value.trimmed().isEmpty() && std::none_of(value.cbegin(), value.cend(), [](QChar c) {
        return c.category() == QChar::Other_Control;
    });
}

bool readMode(const QJsonObject &mode, bool local, QStringList &domains, QStringList &apps, bool &skipped)
{
    if (!mode["domains"].isArray() || !mode["apps"].isArray()) return false;
    for (const auto &entry : mode["domains"].toArray()) {
        const auto rule = entry.toString();
        if (!validText(rule) || coreBypassRuleFor(rule).isEmpty()) return false;
        domains.append(rule);
    }
    for (const auto &entry : mode["apps"].toArray()) {
        const auto rule = entry.toString();
        if (!validText(rule)) return false;
        if (!local) {
            skipped = true;
            continue;
        }
        if (!freetunnel::isValidAppRule(rule)) return false;
        apps.append(rule);
    }
    domains = sanitizedBypassRules(domains);
    apps = freetunnel::sanitizedAppRules(apps);
    return true;
}

std::optional<freetunnel::GeoListDefinition> parseProfileGeoList(const QJsonObject &list)
{
    const auto name = list["name"].toString();
    const auto source = list["source"].toString();
    const auto kind = list["kind"].toString();
    const auto dir = list["direction"].toString();
    if (!validText(name) || !validText(source) || !freetunnel::parseGeoSource(source).valid()
        || (kind != "sites" && kind != "ips") || (dir != "bypass" && dir != "vpn")
        || !list["enabled"].isBool()) return std::nullopt;
    return freetunnel::GeoListDefinition{{}, name, source,
        kind == "sites" ? freetunnel::GeoListKind::Sites : freetunnel::GeoListKind::Ips,
        dir == "bypass" ? freetunnel::GeoDirection::Bypass : freetunnel::GeoDirection::ThroughVpn,
        list["enabled"].toBool()};
}

QJsonObject modeObject(const QStringList &domains, const QStringList &apps)
{
    return {{"domains", QJsonArray::fromStringList(domains)}, {"apps", QJsonArray::fromStringList(apps)}};
}
} // namespace

ProfileFile ProfileFile::capture(const AppSettings &s, const QString &name)
{
    const bool vpn = s.vpn_mode == QLatin1String("selective");
    return {name, (vpn ? s.inactive_profiles : s.profiles).value(name),
            (vpn ? s.inactive_profile_app_rules : s.profile_app_rules).value(name),
            (vpn ? s.profiles : s.inactive_profiles).value(name),
            (vpn ? s.profile_app_rules : s.inactive_profile_app_rules).value(name),
            s.profile_geo_lists.value(name)};
}

bool ProfileFile::write(const QString &fileUrl) const
{
    const auto path = QUrl(fileUrl).toLocalFile();
    if (path.isEmpty() || QFileInfo(path).isSymLink()) return false;
    QJsonArray lists;
    for (const auto &list : geo) {
        lists.append(QJsonObject{{"name", list.name}, {"source", list.source},
            {"kind", list.kind == freetunnel::GeoListKind::Sites ? "sites" : "ips"},
            {"direction", list.direction == freetunnel::GeoDirection::Bypass ? "bypass" : "vpn"},
            {"enabled", list.enabled}});
    }
    const QJsonObject root{{"format", kFormat}, {"version", 1}, {"name", name}, {"platform", kPlatform},
        {"bypass", modeObject(bypassDomains, bypassApps)}, {"vpn", modeObject(vpnDomains, vpnApps)}, {"geo", lists}};
    const auto data = QJsonDocument(root).toJson(QJsonDocument::Compact);
    QSaveFile file(path);
    if (data.size() > kMaxUserTextFileBytes || !file.open(QIODevice::WriteOnly)) return false;
#ifndef Q_OS_WIN
    if (!file.setPermissions(QFile::ReadOwner | QFile::WriteOwner)) return false;
#endif
    return file.write(data) == data.size() && file.commit();
}

std::optional<ProfileFile> ProfileFile::loadFromFile(const QString &fileUrl)
{
    const auto text = safeReadUserTextFile(fileUrl);
    const auto root = QJsonDocument::fromJson(text.toUtf8()).object();
    const QString platform = root["platform"].toString();
    if (root["format"].toString() != QLatin1String(kFormat) || root["version"].toInt() != 1
        || !QStringList{"macos", "windows", "linux", "android"}.contains(platform)
        || !root["geo"].isArray()) return std::nullopt;

    ProfileFile file;
    file.name = root["name"].toString().trimmed();
    if (!validText(file.name) || file.name.size() > kMaxName) return std::nullopt;
    // QSettings treats separators as group boundaries.
    file.name.replace('/', '-').replace('\\', '-');
    const bool local = platform == QLatin1String(kPlatform);
    if (!readMode(root["bypass"].toObject(), local, file.bypassDomains, file.bypassApps, file.skippedApps)
        || !readMode(root["vpn"].toObject(), local, file.vpnDomains, file.vpnApps, file.skippedApps))
        return std::nullopt;

    for (const auto &entry : root["geo"].toArray()) {
        const auto definition = parseProfileGeoList(entry.toObject());
        if (!definition) return std::nullopt;
        file.geo.append(*definition);
    }
    return file;
}

void Backend::insertProfile(const ProfileFile &file)
{
    QString name = file.name;
    for (int n = 2; m_settings.profile_order.contains(name, Qt::CaseInsensitive); ++n) {
        const QString suffix = " " + QString::number(n);
        name = file.name.left(kMaxName - suffix.size());
        if (!name.isEmpty() && name.back().isHighSurrogate()) name.chop(1);
        name = name.trimmed() + suffix;
    }
    const bool vpn = vpnMode() == QLatin1String("selective");
    m_settings.profiles[name] = vpn ? file.vpnDomains : file.bypassDomains;
    m_settings.profile_app_rules[name] = vpn ? file.vpnApps : file.bypassApps;
    m_settings.inactive_profiles[name] = vpn ? file.bypassDomains : file.vpnDomains;
    m_settings.inactive_profile_app_rules[name] = vpn ? file.bypassApps : file.vpnApps;
    auto lists = file.geo;
    for (auto &list : lists) list.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    m_settings.profile_geo_lists[name] = lists;
    m_settings.profile_order << name;
    m_settings.active_profile = name;
    m_settings.domain_bypass_rules = m_settings.profiles.value(name);
    m_settings.app_rules = m_settings.profile_app_rules.value(name);
    syncGeoLists();
    persistSettings();
    emit splitChanged();
}

void Backend::duplicateProfile()
{
    insertProfile(ProfileFile::capture(m_settings, activeProfile()));
}

bool Backend::exportProfile(const QString &name, const QString &fileUrl)
{
    if (m_settings.profiles.contains(name) && ProfileFile::capture(m_settings, name).write(fileUrl)) return true;
    emit errorOccurred(tr("Could not export the profile"));
    return false;
}

QString Backend::previewProfileImport(const QString &fileUrl)
{
    m_importProfile = ProfileFile::loadFromFile(fileUrl);
    if (!m_importProfile) {
        emit errorOccurred(tr("Could not read the split profile"));
        return {};
    }
    QString message = tr("Import “%1” as a new profile? Your connections will keep their current rules.")
                          .arg(m_importProfile->name);
    if (m_importProfile->skippedApps)
        message += "\n\n" + tr("Apps from another platform will be skipped.");
    if (!m_importProfile->geo.isEmpty())
        message += "\n\n" + tr("Geo lists included (%1). Enabled lists will be fetched from their sources. Only import files you trust.")
                                 .arg(m_importProfile->geo.size());
    return message;
}

void Backend::confirmProfileImport()
{
    // Use the exact data that was previewed, even if the file has been replaced.
    auto file = std::exchange(m_importProfile, std::nullopt);
    if (file) insertProfile(*file);
}
