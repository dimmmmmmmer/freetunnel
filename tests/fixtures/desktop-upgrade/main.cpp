// cppcheck-suppress-file missingIncludeSystem
#include "core/AppSettings.h"

#include <QCoreApplication>
#include <QFile>
#include <QSettings>
#include <QTemporaryDir>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QTemporaryDir directory;
    if (!directory.isValid() || app.arguments().size() != 2) return 1;
    QCoreApplication::setOrganizationName(QStringLiteral("FreeTunnelTest"));
    QCoreApplication::setApplicationName(QStringLiteral("PreviousRelease"));
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, directory.path());

    AppSettings cfg;
    cfg.language = "ru";
    cfg.theme_mode = "light";
    cfg.dns_through_vpn = true;
    cfg.networks.active = true;
    cfg.networks.through = true;
    cfg.networks.delaySeconds = 30;
    cfg.networks.included.mobile = true;
    cfg.networks.included.patterns = {"Name-*"};
    cfg.networks.excluded.names = {"Home"};
    const QString work = QStringLiteral("Work");
    cfg.profiles = {{"Default", {}}, {work, {"direct.example", "192.0.2.0/24"}}};
    cfg.inactive_profiles[work] = {"tunnel.example"};
    cfg.profile_app_rules[work] = {"browser"};
    cfg.inactive_profile_app_rules[work] = {"editor"};
    cfg.active_profile = work;
    cfg.config_profiles["sample.toml"] = work;
    cfg.domain_bypass_rules = cfg.profiles.value(work);
    cfg.profile_order = {"Default", work};
    if (!saveAppSettings(cfg)) return 1;

    QFile source(QSettings().fileName());
    QFile destination(app.arguments().at(1));
    if (!source.open(QIODevice::ReadOnly) || !destination.open(QIODevice::WriteOnly)) return 1;
    const auto data = source.readAll();
    return !data.isEmpty() && destination.write(data) == data.size() && destination.flush() ? 0 : 1;
}
