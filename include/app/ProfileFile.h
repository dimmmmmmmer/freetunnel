#pragma once

#include <optional>

#include "core/AppSettings.h"

// Only split rules cross the file boundary. Server credentials, assignments,
// the global mode and geo download caches stay on the originating device.
struct ProfileFile {
    QString name;
    QStringList bypassDomains, bypassApps;
    QStringList vpnDomains, vpnApps;
    QList<freetunnel::GeoListDefinition> geo;
    bool skippedApps = false;

    static ProfileFile capture(const AppSettings &settings, const QString &name);
    static std::optional<ProfileFile> loadFromFile(const QString &fileUrl);
    bool write(const QString &fileUrl) const;
};
