// cppcheck-suppress-file missingIncludeSystem
#include "core/InstalledApps.h"

#include "core/AppRules.h"
#include "core/AppShortcut.h"

#ifdef Q_OS_WIN
// clang-format off
#include <windows.h>
#include <shlobj.h>
// clang-format on
#endif

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QSet>
#include <QSettings>
#include <QStandardPaths>

#include <algorithm>

namespace freetunnel {

namespace {

#ifdef Q_OS_WIN
// The machine-wide Start Menu. SHGetKnownFolderPath rather than %ProgramData%
// because the folder can be redirected, and a redirected one is exactly the
// case where guessing the path finds nothing.
QString commonStartMenuPrograms()
{
    PWSTR raw = nullptr;
    if (FAILED(::SHGetKnownFolderPath(FOLDERID_CommonPrograms, 0, nullptr, &raw)))
        return {};
    const QString path = QString::fromWCharArray(raw);
    ::CoTaskMemFree(raw);
    return path;
}
#endif

bool isTrue(const QString &v)
{
    return v.compare(QLatin1String("true"), Qt::CaseInsensitive) == 0;
}

#if !defined(Q_OS_WIN) && !defined(Q_OS_MACOS)
void appendLinuxApps(QList<InstalledApp> *out)
{
    for (const QString &dirPath : applicationDirectories()) {
        QDir dir(dirPath);
        if (!dir.exists())
            continue;
        QDirIterator entries(dirPath, {QStringLiteral("*.desktop")}, QDir::Files | QDir::Hidden,
                             QDirIterator::Subdirectories);
        while (entries.hasNext()) {
            const QString path = entries.next();
            QFile f(path);
            if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
                continue;
            const QString contents = QString::fromUtf8(f.readAll());
            if (!desktopEntryIsVisibleApplication(contents))
                continue;
            const QString exe = resolveApplicationTarget(path);
            if (exe.isEmpty())
                continue; // names a program that is not actually installed
            QString name = displayNameFromDesktopEntry(contents);
            if (name.isEmpty())
                name = QFileInfo(exe).fileName();
            out->append(InstalledApp{name, exe});
        }
    }
}
#endif

#ifdef Q_OS_WIN
// App Paths includes programs registered without a Start Menu shortcut.
void appendRegisteredApps(QList<InstalledApp> *out)
{
    for (const auto &root : {QStringLiteral("HKEY_LOCAL_MACHINE"), QStringLiteral("HKEY_CURRENT_USER")}) {
        for (const auto format : {QSettings::Registry64Format, QSettings::Registry32Format}) {
            QSettings registry(root + QStringLiteral("\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\App Paths"), format);
            const auto paths = registry.childGroups();
            for (const auto &key : paths) {
                QString path = registry.value(key + QStringLiteral("/.")).toString().trimmed();
                if (path.size() > 2 && path.front() == QLatin1Char('"') && path.back() == QLatin1Char('"'))
                    path = path.mid(1, path.size() - 2);
                const QFileInfo file(path);
                if (file.isAbsolute() && file.suffix().compare(QLatin1String("exe"), Qt::CaseInsensitive) == 0 && file.isFile())
                    out->append({file.completeBaseName(), file.absoluteFilePath()});
            }
        }
    }
}

void appendWindowsApps(QList<InstalledApp> *out)
{
    // The Start Menu is the list a person already has in their head, which is
    // why it is used rather than the uninstall registry: the registry knows
    // about installed packages, not about the things someone clicks.
    for (const QString &dirPath : applicationDirectories()) {
        if (!QDir(dirPath).exists())
            continue;
        QDirIterator it(dirPath, {QStringLiteral("*.lnk")}, QDir::Files,
                        QDirIterator::Subdirectories);
        while (it.hasNext()) {
            const QString linkPath = it.next();
            const QString exe = resolveApplicationTarget(linkPath);
            if (exe.isEmpty())
                continue;
            // Shortcuts to documents, help files and web pages live in the same
            // tree. Only a program can be a rule.
            if (QFileInfo(exe).suffix().compare(QLatin1String("exe"), Qt::CaseInsensitive) != 0)
                continue;
            out->append(InstalledApp{QFileInfo(linkPath).completeBaseName(), exe});
        }
    }
}
#endif

#ifdef Q_OS_MACOS
void appendMacApps(QList<InstalledApp> *out)
{
    for (const QString &dirPath : applicationDirectories()) {
        QDir dir(dirPath);
        if (!dir.exists())
            continue;
        // Descend into folders, but do not walk the contents of every bundle.
        QStringList pending{dirPath};
        while (!pending.isEmpty()) {
            const QDir folder(pending.takeLast());
            const auto children = folder.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::Hidden);
            for (const auto &child : children) {
                const auto bundle = child.absoluteFilePath();
                if (child.suffix().compare(QLatin1String("app"), Qt::CaseInsensitive) != 0) {
                    if (!child.isSymLink()) pending.append(bundle);
                    continue;
                }
                const QString exe = resolveApplicationTarget(bundle);
                if (!exe.isEmpty()) out->append(InstalledApp{child.completeBaseName(), exe});
            }
        }
    }
}
#endif

} // namespace

QStringList applicationDirectories()
{
    QStringList dirs = QStandardPaths::standardLocations(QStandardPaths::ApplicationsLocation);
#if defined(Q_OS_MACOS)
    // Include system bundles and their nested Utilities folders omitted by Qt.
    dirs << QStringLiteral("/System/Applications") << QStringLiteral("/System/Library/CoreServices")
         << QStringLiteral("/System/Library/Input Methods") << QStringLiteral("/Library/Input Methods");
#elif defined(Q_OS_WIN)
    const QString common = commonStartMenuPrograms();
    if (!common.isEmpty())
        dirs << common;
#else
    dirs << QDir::homePath() + QStringLiteral("/.local/share/flatpak/exports/share/applications")
         << QStringLiteral("/var/lib/flatpak/exports/share/applications")
         << QStringLiteral("/var/lib/snapd/desktop/applications");
#endif
    dirs.removeDuplicates();
    return dirs;
}

bool desktopEntryIsVisibleApplication(const QString &contents)
{
    if (desktopEntryValue(contents, QStringLiteral("Type")) != QLatin1String("Application"))
        return false;
    if (isTrue(desktopEntryValue(contents, QStringLiteral("Hidden"))))
        return false;
    return true;
}

QString displayNameFromDesktopEntry(const QString &contents)
{
    return desktopEntryValue(contents, QStringLiteral("Name"));
}

QList<InstalledApp> installedApplications()
{
    QList<InstalledApp> apps;
#if defined(Q_OS_WIN)
    appendWindowsApps(&apps);
    appendRegisteredApps(&apps);
#elif defined(Q_OS_MACOS)
    appendMacApps(&apps);
#else
    appendLinuxApps(&apps);
#endif

    const Qt::CaseSensitivity cs = appPathCaseSensitivity();
    std::sort(apps.begin(), apps.end(), [](const InstalledApp &a, const InstalledApp &b) {
        const int byName = a.name.localeAwareCompare(b.name);
        if (byName != 0)
            return byName < 0;
        return a.executablePath < b.executablePath;
    });

    // One program commonly has several entries — a Flatpak beside a distribution
    // package, or a Start Menu shortcut in both the machine-wide and the
    // per-user tree. Keeping the first means keeping the name that sorted first,
    // which is stable between runs.
    QList<InstalledApp> unique;
    QSet<QString> seen;
    unique.reserve(apps.size());
    for (const InstalledApp &app : std::as_const(apps)) {
        const QString key = cs == Qt::CaseInsensitive ? app.executablePath.toLower() : app.executablePath;
        if (seen.contains(key))
            continue;
        seen.insert(key);
        unique.append(app);
    }
    return unique;
}

} // namespace freetunnel
