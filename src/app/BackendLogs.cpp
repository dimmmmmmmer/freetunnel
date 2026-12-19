// cppcheck-suppress-file missingIncludeSystem
#include "app/Backend.h"

#include "app/WholeTextRendering.h"
#include "core/AppUiUtils.h"

#include <QClipboard>
#include <QDateTime>
#include <QFile>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QProcess>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTime>
#include <QUrl>
#include <QVariantMap>

// Keep the on-disk log from growing without bound: if it exceeds the cap,
// drop the oldest entries and keep the most recent tail.
void Backend::trimLogFile() {
    const QString p = logPath();
    QFileInfo fi(p);
    if (!fi.exists() || fi.size() <= 5 * 1024 * 1024) // 5 MB cap
        return;
    QFile f(p);
    if (!f.open(QIODevice::ReadOnly))
        return;
    f.seek(fi.size() - 2 * 1024 * 1024); // keep the last ~2 MB
    f.readLine();                        // discard the partial first line
    const QByteArray tail = f.readAll();
    f.close();
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        f.write("... (older log entries trimmed) ...\n");
        f.write(tail);
        f.close();
    }
}

// The core emits self-describing lines like
//   "26.06.2026 19:57:38.006946 INFO [4439691] CATEGORY: message"
// Re-prefixing those with our own time + a "CORE" level showed the date, time and
// level twice. Parse the core's own timestamp/level out and keep only the message,
// so the row matches the other entries (time + level + text, no duplication).
void Backend::appendCoreLog(const QString &raw) {
    if (!m_settings.logging_enabled)
        return;
    static const QRegularExpression re(
            QStringLiteral("^\\d{2}\\.\\d{2}\\.\\d{4}\\s+(\\d{2}:\\d{2}:\\d{2})\\.\\d+\\s+(\\w+)\\s+(.*)$"));
    const QRegularExpressionMatch m = re.match(raw);
    if (!m.hasMatch()) {
        // Unrecognised shape (e.g. a truncated first line) — keep it verbatim.
        recordLogLine(QTime::currentTime().toString(QStringLiteral("HH:mm:ss")),
                      QStringLiteral("CORE"), raw);
        return;
    }
    const QString lv = m.captured(2).toUpper();
    const QString level = (lv == QLatin1String("ERROR") || lv == QLatin1String("ERR")
                           || lv == QLatin1String("FATAL"))
            ? QStringLiteral("ERROR")
            : (lv == QLatin1String("WARN") || lv == QLatin1String("WARNING"))
                    ? QStringLiteral("WARN")
                    : QStringLiteral("CORE"); // keep INFO/DEBUG/etc. tagged as core
    recordLogLine(m.captured(1), level, m.captured(3));
}

void Backend::appendLog(const QString &level, const QString &msg) {
    recordLogLine(QTime::currentTime().toString(QStringLiteral("HH:mm:ss")), level, msg);
}

// Single writer for the user-visible log. The core no longer shares this file —
// it writes its own, inside the helper, and its lines reach us over IPC — so
// everything on disk is put there by this process, and CORE lines have to be
// persisted here or they would live only in the in-memory view.
void Backend::recordLogLine(const QString &time, const QString &level, const QString &msg) {
    if (!m_settings.logging_enabled)
        return;
    // Incremental insert: the virtualized ListView only re-lays the new row, so a
    // connect-time burst no longer stalls the UI (and no coalescing is needed).
    m_logModel.append(time, level, msg);
    const QString lp = logPath();
    QDir().mkpath(QFileInfo(lp).absolutePath());
    // The log can contain connection/domain info — keep it owner-only. Set perms
    // only when first creating the file to avoid a syscall on every line.
    const bool logExisted = QFileInfo::exists(lp);
    QFile f(lp);
    if (f.open(QIODevice::Append | QIODevice::Text)) {
        const QString line = QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd"))
                + QLatin1Char(' ') + time + QLatin1Char('\t') + level + QLatin1Char('\t') + msg
                + QLatin1Char('\n');
        f.write(line.toUtf8());
        f.close();
        if (!logExisted)
            QFile::setPermissions(lp, QFileDevice::ReadOwner | QFileDevice::WriteOwner);
    }
}

// Load the most recent on-disk log lines into the in-memory view at startup so
// history isn't lost across restarts.
void Backend::loadLogTail() {
    QFile f(logPath());
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
        return;
    // A long session can leave several MiB here. Read enough complete
    // lines for the view, expanding for long records or runs of empty lines.
    constexpr int limit = 200;
    const qint64 size = f.size();
    QStringList lines;
    for (qint64 window = 32 * 1024; ; window *= 2) {
        const qint64 offset = qMax<qint64>(0, size - window);
        if (!f.seek(offset)) return;
        if (offset > 0) f.readLine(); // Drop a partial line before decoding UTF-8.
        lines = QString::fromUtf8(f.readAll()).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
        if (offset == 0 || lines.size() >= limit) break;
    }
    const int start = qMax(0, lines.size() - limit);
    for (int i = start; i < lines.size(); ++i) {
        const QStringList parts = lines.at(i).split(QLatin1Char('\t'));
        if (parts.size() >= 3)
            m_logModel.append(parts.at(0).section(QLatin1Char(' '), 1, 1), parts.at(1),
                              parts.mid(2).join(QLatin1Char('\t')));
        else
            m_logModel.append(QString(), QStringLiteral("CORE"), lines.at(i));
    }
}

void Backend::renderWholeText(QObject *textEdit) const {
    freetunnel::renderWholeText(textEdit);
}

void Backend::copyToClipboard(const QString &text) const {
    if (auto *cb = QGuiApplication::clipboard())
        cb->setText(text);
}

namespace {

QString userFileRefusalText(UserFileRefusal refusal)
{
    switch (refusal) {
    case UserFileRefusal::OutsideUserFolders:
        return Backend::tr("A certificate can be loaded only from your home, Downloads, Documents, "
                           "Desktop or temporary files folder. Copy it there, or paste it into the "
                           "certificate field.");
    case UserFileRefusal::SymLink:
        return Backend::tr("That file is a link to another file. Choose the file itself, or "
                           "paste the certificate into the field.");
    case UserFileRefusal::TooLarge:
        return Backend::tr("That file is over 1 MB, too large to be a certificate");
    default:
        return Backend::tr("Could not read the file");
    }
}

} // namespace

// The certificate field is the one thing that reads files here. A file the
// reader refuses comes back empty, and the field took that as the certificate:
// whatever was pasted there was gone, with nothing to say why, and Save wrote
// certificate = "". The editor now keeps the field when nothing comes back, so
// this is where the user hears why.
QString Backend::readTextFile(const QString &pathOrUrl) {
    UserFileRefusal refusal = UserFileRefusal::None;
    const QString text = safeReadUserTextFile(pathOrUrl, kMaxUserTextFileBytes, &refusal);
    if (refusal != UserFileRefusal::None)
        emit errorOccurred(userFileRefusalText(refusal));
    else if (text.trimmed().isEmpty())
        emit errorOccurred(tr("That file is empty"));
    return text;
}

QString Backend::readBundledText(const QUrl &url) const {
    // qrc-only on purpose: this feeds Icon.qml's SVG recolor and replaces the
    // former QML_XHR_ALLOW_FILE_READ escape hatch, which opened QML XHR to
    // arbitrary local files.
    QString path;
    if (url.scheme() == QLatin1String("qrc"))
        path = QLatin1Char(':') + url.path();
    else if (url.toString().startsWith(QLatin1String(":/")))
        path = url.toString();
    else
        return QString();
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return QString();
    return QString::fromUtf8(f.readAll());
}

QString Backend::logText() const {
    return m_logModel.toPlainText();
}

void Backend::clearLogs() {
    m_logModel.clear();
    // Nothing else writes this file any more: the core logs into its own buffer
    // inside the helper and its lines reach us over IPC, so there is no open
    // descriptor to work around and no reason to defer to a disconnect.
    QFile::remove(logPath());
}

void Backend::openLogFolder() {
    QString path = m_settings.log_path;
    if (path.isEmpty()) {
        path = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
                + QStringLiteral("/freetunnel.log");
    }
    const QString dir = QFileInfo(path).absolutePath();
#if defined(Q_OS_MACOS)
    if (QFileInfo::exists(path))
        QProcess::startDetached(QStringLiteral("open"), {QStringLiteral("-R"), path});
    else
        QProcess::startDetached(QStringLiteral("open"), {dir});
#elif defined(Q_OS_WIN)
    if (QFileInfo::exists(path)) {
        // Not an argument list. Explorer does not parse its command line the way
        // everything else does: it wants /select,"<path>" with the quotes around
        // the path alone, and Qt — correctly, for any other program — quotes an
        // argument containing spaces as a whole, producing "/select,C:\Users\John
        // Doe\...". Explorer makes nothing of that and opens its default
        // location instead, so the button did nothing useful for anyone whose
        // account name has a space in it. setNativeArguments is the documented
        // way to hand Windows the string it actually wants.
        QProcess explorer;
        explorer.setProgram(QStringLiteral("explorer.exe"));
        explorer.setNativeArguments(QStringLiteral("/select,\"") + QDir::toNativeSeparators(path)
                                    + QLatin1Char('"'));
        explorer.startDetached();
    } else {
        QProcess explorer;
        explorer.setProgram(QStringLiteral("explorer.exe"));
        explorer.setNativeArguments(QLatin1Char('"') + QDir::toNativeSeparators(dir)
                                    + QLatin1Char('"'));
        explorer.startDetached();
    }
#else
    QProcess::startDetached(QStringLiteral("xdg-open"), {dir});
#endif
}
