// cppcheck-suppress-file missingIncludeSystem
#include "app/Backend.h"

#include <QClipboard>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileDevice>
#include <QFileInfo>
#include <QGuiApplication>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QUrl>

#include "BackendConfigShared.h"
#include "SubscriptionController.h"
#include "core/ConfigImport.h"
#include "core/ConfigPaths.h"
#include "core/ConfigStore.h"
#include "core/ConfigToml.h"
#include "core/CredentialStore.h"
#include "core/DeepLink.h"

bool Backend::importFromClipboard()
{
    const QString text = QGuiApplication::clipboard()->text().trimmed();
    if (text.isEmpty()) {
        emit errorOccurred(tr("Clipboard is empty"));
        return false;
    }
    if (text.startsWith(QStringLiteral("tt://")) || text.contains(QStringLiteral("tt=")))
        return importLinkBatch(text);
    emit errorOccurred(tr("No tt:// link in the clipboard"));
    return false;
}

bool Backend::importLinkBatch(const QString &text)
{
    if (text.size() > 1024 * 1024 || text.toUtf8().size() > 1024 * 1024) {
        emit errorOccurred(tr("Choose up to 100 links or files, no larger than 1 MB each."));
        return false;
    }
    const QStringList links = text.split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts);
    int starts = 0;
    for (const QString &link : links) {
        if (link.startsWith(QStringLiteral("tt://")) || link.startsWith(QStringLiteral("https://trusttunnel.org/qr.html"))
                || link.startsWith(QStringLiteral("https://www.trusttunnel.org/qr.html")))
            ++starts;
    }
    // Keep accepting an individual link whose payload was line-wrapped.
    if (starts <= 1)
        return importDeepLink(text);
    if (links.size() > 100) {
        emit errorOccurred(tr("Choose up to 100 links or files, no larger than 1 MB each."));
        return false;
    }
    // Main.qml queues confirmations, so a later link cannot replace the question
    // already on screen. Invalid entries do not stop the remaining links.
    for (const QString &link : links)
        importDeepLink(link);
    return false; // Each valid link still needs the user's confirmation.
}

void Backend::importFiles(const QStringList &paths)
{
    if (paths.size() > 100) {
        emit errorOccurred(tr("Choose up to 100 links or files, no larger than 1 MB each."));
        return;
    }
    for (const QString &path : paths)
        importFile(path);
}

bool Backend::finalizeImportedConfig(const QString &target, bool hadNoActive, bool targetPreExisted)
{
    // A new config has the key its file brings, which the migration below moves
    // into the store, or none: not one left at this path by a config that was
    // called the same. (A replace has dealt with its entry already.)
    if (!targetPreExisted) {
        QFile file(target);
        const QString text = file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
        if (freetunnel::parseConfigToml(text).clientRandomAuthKey.isEmpty())
            freetunnel::backend_config::dropLeftoverAuthKey(target);
    }
    freetunnel::SecretRefused refused = freetunnel::SecretRefused::None;
    if (!freetunnel::migrateConfigPassword(target, &refused)) {
        // Only remove what we created. On the replace path this is the user's
        // own config, and deleting it because a keyring was locked is exactly the
        // data loss the create/edit path was fixed for.
        if (!targetPreExisted)
            QFile::remove(target);
        // Said as the editor says it: the password was stored (and has been put
        // back), and it is the key the store would not take.
        if (refused == freetunnel::SecretRefused::AuthKey) {
            recheckCredentialStorage();
            emit errorOccurred(freetunnel::backend_config::authKeyNotStoredMessage());
        } else {
            reportPasswordNotStored();
        }
        return false;
    }
    QStringList stored = loadStoredConfigs();
    if (!stored.contains(target)) {
        stored.prepend(target);
        saveStoredConfigs(stored);
    }
    reloadConfigs();
    if (hadNoActive) {
        m_activePath = target;
        m_settings.last_config_path = target;
        persistSettings();
        emit configChanged();
    }
    emit configImported(nameForPath(target));
    return true;
}

// A link says these in its question, before anything is added. A file the user
// picked is added at once, and said nothing: this notice takes the place of the
// "Config added" one. Empty when there is nothing to say. Split out of
// importFile().
static QString importedFileNotice(const QString &name, bool skipVerification, bool subscriptionRemoved,
                                  bool certificateTrimmed)
{
    QString notice;
    if (skipVerification)
        notice = Backend::tr("Config added: %1. It turns off server certificate verification.").arg(name);
    QStringList notes;
    if (subscriptionRemoved)
        notes << freetunnel::subscriptionNotKeptNote();
    if (certificateTrimmed)
        notes << freetunnel::certificateExtraIgnoredNote();
    if (notes.isEmpty())
        return notice;
    if (notice.isEmpty())
        notice = Backend::tr("Config added: %1.").arg(name);
    return notice + QLatin1Char(' ') + notes.join(QLatin1Char(' '));
}

// A file's value, to show in a message: cut short, and with anything that is not
// printable made a space.
static QString shownValue(QString value)
{
    value = value.left(40);
    for (QChar &ch : value) {
        if (!ch.isPrint())
            ch = QLatin1Char(' ');
    }
    return value.trimmed();
}

bool Backend::importFile(const QString &path)
{
    QString p = path;
    if (p.startsWith(QStringLiteral("file://")))
        p = QUrl(p).toLocalFile();
    if (!QFileInfo::exists(p)) {
        emit errorOccurred(tr("File not found: %1").arg(p));
        return false;
    }
    QString content;
    QString importErr;
    if (!freetunnel::backend_config::readValidatedImportContent(p, &content, &importErr)) {
        if (importErr == QLatin1String("links"))
            return importLinkBatch(content);
        if (importErr == QLatin1String("export"))
            return importEndpointExport(content, QFileInfo(p).completeBaseName());
        if (importErr == QLatin1String("large"))
            emit errorOccurred(tr("Choose up to 100 links or files, no larger than 1 MB each."));
        else if (importErr == QLatin1String("read"))
            emit errorOccurred(tr("Could not read the file"));
        else if (importErr == QLatin1String("authkey"))
            emit errorOccurred(tr("Not a valid TrustTunnel config: %1")
                                       .arg(QCoreApplication::translate("DeepLink",
                                                                        "malformed client_random_auth_key value")));
        else if (importErr == QLatin1String("tlsprofile"))
            emit errorOccurred(tr("Not a valid TrustTunnel config: tls_profile \"%1\" is not one TrustTunnel knows")
                                       .arg(shownValue(freetunnel::endpointTlsProfile(content))));
        else if (importErr == QLatin1String("routes"))
            emit errorOccurred(tr("Excluded routes cover an entire address family."));
        else if (importErr == QLatin1String("certificate"))
            emit errorOccurred(tr("Not a valid TrustTunnel config: %1")
                                       .arg(QCoreApplication::translate("DeepLink", "malformed certificate")));
        else
            emit errorOccurred(tr("Not a valid TrustTunnel config (missing address or credentials)"));
        return false;
    }
    // Out before the copy is written. The address holds the VPN password in plain
    // text, and finalizeImportedConfig() moves only the password itself to the
    // credential store: kept, the address would stay on disk as the file had it.
    bool subscriptionRemoved = false;
    content = freetunnel::withoutSubscription(content, &subscriptionRemoved);
    // And the certificate keeps only its certificates. A file that combines the
    // certificate with its private key is as easy to pick as the certificate
    // alone, and the key would be stored, then shared with every link and export
    // made from the config. Only those lines change.
    bool certificateTrimmed = false;
    content = freetunnel::withCertificatesOnly(content, &certificateTrimmed);
    QString target;
    if (!freetunnel::backend_config::copyImportIntoAppConfigDir(content, p, &target)) {
        emit errorOccurred(tr("Could not write config"));
        return false;
    }
    if (!finalizeImportedConfig(target, m_activePath.isEmpty()))
        return false;
    const bool skipVerification = freetunnel::parseConfigToml(content).skipVerification;
    const QString notice =
            importedFileNotice(nameForPath(target), skipVerification, subscriptionRemoved, certificateTrimmed);
    if (!notice.isEmpty())
        emit errorOccurred(notice);
    return true;
}

// Put the config a failed replace was about to overwrite back on disk — a link
// that cannot be imported must not cost the user the config they already had.
void Backend::restoreReplacedConfig(const QString &target, const QByteArray &previousToml)
{
    if (!previousToml.isEmpty())
        freetunnel::backend_config::writeConfigFile(target, previousToml);
}

// The existing config this link would land on top of, or empty when it collides
// with nothing. Resolved against what is really on disk: on a case-insensitive
// filesystem the link's "work.toml" collides with the user's "Work.toml", and
// every path-keyed operation below — the credential entry to drop, the
// configs.json membership test, the name shown in the dialog — has to use the
// name the user's config actually has. Deriving them from the link's casing
// instead let a link replace a config while its real password survived under the
// other key, ready to be sent to the link author's server.
//
// And under the names earlier versions gave it. A name past the limit is cut
// now, and a config imported before that has it whole. 1.2.0 turned spaces into
// '_', so a config imported then from "My Server" is My_Server.toml. Looked for
// under today's name alone, the same link sent again found nothing to replace and
// added a second copy. The whole name comes first: it can only be the config this
// link made, while the cut one can belong to another whose name has the same
// first 50 characters, which the question could not tell apart from this one.
QString Backend::deepLinkCollisionPath(const freetunnel::PreparedImport &prepared) const
{
    // The config made from the same subscription comes first, whatever either is
    // called: it is the one this import updates.
    if (!prepared.existingPath.isEmpty() && m_paths.contains(prepared.existingPath))
        return prepared.existingPath;
    const QString base = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    for (const QString &name : {prepared.unclippedFileName, prepared.fileName, prepared.legacyFileName}) {
        // existingConfigPath() takes an empty name for the directory itself.
        const QString found = name.isEmpty() ? QString() : freetunnel::existingConfigPath(base, name);
        if (!found.isEmpty())
            return found;
    }
    return QString();
}

// The file an import is written to. Split out of importPreparedDeepLink(), so a
// subscription's import knows it before anything is written.
QString Backend::importTargetFor(const freetunnel::PreparedImport &prepared, bool replaceExisting) const
{
    const QString base = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    QDir().mkpath(base);
    // The name comes from the link, so writing it straight would let a link
    // silently take over an existing config: the row already sits in configs.json
    // (no new entry appears) while its TOML and keychain entry now point at the
    // link author's server. Replacing is a legitimate thing to want — updating a
    // server you already have — but it is the USER's call, made in the dialog, not
    // the link's.
    const QString collision = deepLinkCollisionPath(prepared);
    return replaceExisting && !collision.isEmpty()
            ? collision
            : freetunnel::uniqueOwnerConfigPath(QFileInfo(prepared.fileName).completeBaseName());
}

bool Backend::importPreparedDeepLink(const freetunnel::PreparedImport &prepared, const QString &target)
{
    // A file already there is the config the user chose to replace: otherwise
    // importTargetFor() names one that is not.
    const bool replacing = QFileInfo::exists(target);

    // Enough to put the old config back if this goes wrong.
    QByteArray previousToml;
    if (replacing) {
        QFile old(target);
        if (old.open(QIODevice::ReadOnly))
            previousToml = old.readAll();
        // The credential is keyed by config PATH. A link carrying its own
        // password overwrites it below; one that carries NONE would otherwise
        // inherit the user's real password and hand it to whatever server the
        // link names, so drop it explicitly in that case. (Deliberately no
        // read-back to "restore later": reading another build's keychain entry
        // can block on an authorization prompt, and a passwordless replace is
        // the hostile case anyway — losing that password is the correct outcome.)
        const freetunnel::ConfigToml incoming = freetunnel::parseConfigToml(prepared.tomlContent);
        if (incoming.password.isEmpty()) {
            freetunnel::CredentialStore::deletePassword(
                    freetunnel::CredentialStore::keyForConfigPath(target));
        }
        // The auth key is the same: the server before it checked this key, and the
        // one the link names may check another or none. A link without one must
        // not hand the old provider's key to its server, nor keep a key that its
        // server does not ask for. A key the link carries overwrites it below.
        if (incoming.clientRandomAuthKey.isEmpty()) {
            freetunnel::CredentialStore::deletePassword(
                    freetunnel::CredentialStore::keyForConfigAuthKey(target));
        }
    }

    if (!freetunnel::backend_config::writeConfigFile(target, prepared.tomlContent.toUtf8())) {
        emit errorOccurred(tr("Could not write config"));
        if (replacing)
            restoreReplacedConfig(target, previousToml);
        return false;
    }
    if (!finalizeImportedConfig(target, m_activePath.isEmpty(), replacing)) {
        if (replacing)
            restoreReplacedConfig(target, previousToml);
        return false;
    }
    // Another server now: the subscription the config came from would put the
    // old one back at its next refresh.
    if (replacing)
        forgetSubscription(target);
    // Replacing the config the tunnel is currently built from leaves the session
    // running the old server — rebuild it, like selecting a different config does.
    if (replacing && target == m_activePath && (m_connected || m_connecting))
        reconnectActiveConfig();
    return true;
}

// What to say about a link prepareDeepLinkImport() refused. The parser's words
// are a fragment, "truncated TLV header", and need saying what they are about. A
// link this version cannot use yet is not broken, and its message is a sentence.
static QString linkRefusedMessage(const QString &err, freetunnel::LinkRefusal why)
{
    return why == freetunnel::LinkRefusal::Damaged ? Backend::tr("Link error: %1").arg(err) : err;
}

// The question before a link or an endpoint's export is added, and the link the
// answer is given with (PreparedImport::link). Split out of importDeepLink().
void Backend::askToImport(const freetunnel::PreparedImport &prepared, const QStringList &notes)
{
    const QString collision = deepLinkCollisionPath(prepared);
    const QString existingName = collision.isEmpty() ? QString() : nameForPath(collision);

    // Say what is actually happening and nothing else. A collision replaces the
    // generic question rather than stacking on top of it — the buttons already
    // read Replace / Add copy — and the certificate line is a technical fact the
    // user cannot see any other way, so it is the one warning worth keeping.
    QStringList lines;
    if (existingName.isEmpty()) {
        lines << (prepared.fromFile ? tr("Add a VPN server from this file?") : tr("Add a VPN server from this link?"));
    } else {
        lines << tr("“%1” already exists. Replace it, or add this as a separate config?")
                         .arg(existingName);
    }
    // The server, not just the name. The name comes from the link and is the one
    // thing an attacker fully controls, so a decision made on the name alone can
    // be made on a lie; the hostname is what the config will actually connect to.
    const freetunnel::ConfigToml incoming = freetunnel::parseConfigToml(prepared.tomlContent);
    if (!incoming.hostname.isEmpty())
        lines << tr("Server: %1").arg(incoming.hostname);
    // A name in one alphabet is ordinary; a name in two is how "Wоrk" with a
    // Cyrillic о is made to read like a config the user already has. Sanitizing it
    // away is not possible — Cyrillic names are legitimate here — so say it.
    if (freetunnel::nameMixesScripts(QFileInfo(prepared.fileName).completeBaseName()))
        lines << tr("This name mixes letters from different alphabets.");
    if (prepared.skipVerification) {
        lines << (prepared.fromFile ? tr("This file turns off server certificate verification.")
                                    : tr("This link turns off server certificate verification."));
    }
    // A subscription link that also carries its server. What is added is that
    // server as the link has it today, and a subscription is what a user expects
    // to keep it up to date.
    if (prepared.subscriptionNotKept)
        lines << freetunnel::subscriptionNotKeptNote();
    // The link's certificate came with something else, such as a private key,
    // which the config will not have.
    if (prepared.certificateExtraIgnored)
        lines << freetunnel::certificateExtraIgnoredNote();
    // A server from elsewhere in place of one a subscription keeps up to date: the
    // subscription would put its own back. Another subscription's server too,
    // which the config would then update from instead. Only the same
    // subscription's import, which links the config to it again, says nothing.
    if (!collision.isEmpty() && collision != prepared.existingPath && m_subscriptions->isLinked(collision))
        lines << tr("“%1” updates from a subscription. Replacing it stops that.").arg(existingName);
    lines << notes;
    const QString message = lines.join(QLatin1Char('\n'));

    emit deepLinkImportConfirmationRequired(message, prepared.link, existingName);
}

bool Backend::importDeepLink(const QString &link)
{
    // A link with a subscription address asks first whether to fetch it, with
    // experimental/subscriptions on (BackendSubscriptions.cpp).
    if (offerSubscriptionLink(link))
        return false;
    QString err;
    freetunnel::LinkRefusal why = freetunnel::LinkRefusal::Damaged;
    auto prepared = freetunnel::prepareDeepLinkImport(link, &err, &why);
    if (!prepared) {
        emit errorOccurred(linkRefusedMessage(err, why));
        return false;
    }
    // Every deep link is attacker-reachable: a web page can invoke the scheme
    // handler unattended, and an imported config becomes the active one (and the
    // connect target) when the user has none — so "freetunnel://connect" right
    // after would route everything through the link author's server. Confirmation
    // is therefore mandatory for ALL links, not only the ones that also turn off
    // certificate verification.
    askToImport(*prepared);
    return false;
}

// The TOML file a TrustTunnel endpoint exports. It is read as the link with the
// same server is, and asked about the same way before anything is added, which a
// link's answer then does (confirmDeepLinkImport): whoever sent the file chose
// the server, as whoever sends a link does, and its name can clash with a config
// the user has. fileName names it when the export does not.
bool Backend::importEndpointExport(const QString &content, const QString &fileName)
{
    if (offerSubscriptionExport(content, fileName))
        return false;
    QString err;
    freetunnel::LinkRefusal why = freetunnel::LinkRefusal::Damaged;
    const auto prepared = freetunnel::prepareEndpointExportImport(content, fileName, &err, &why);
    if (!prepared) {
        emit errorOccurred(why == freetunnel::LinkRefusal::Damaged ? tr("Not a valid TrustTunnel config: %1").arg(err)
                                                                  : err);
        return false;
    }
    askToImport(*prepared);
    return false;
}

bool Backend::confirmDeepLinkImport(const QString &link, bool replaceExisting)
{
    // The answer to a question about a subscription's server comes with the
    // import's token, never with a link that would carry its address.
    if (m_settings.subscriptions_enabled && SubscriptionController::isImportToken(link))
        return confirmPendingSubscriptionImport(link, replaceExisting);
    QString err;
    freetunnel::LinkRefusal why = freetunnel::LinkRefusal::Damaged;
    auto prepared = freetunnel::prepareDeepLinkImport(link, &err, &why);
    if (!prepared) {
        emit errorOccurred(linkRefusedMessage(err, why));
        return false;
    }
    return importPreparedDeepLink(*prepared, importTargetFor(*prepared, replaceExisting));
}
