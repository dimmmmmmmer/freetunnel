// cppcheck-suppress-file missingIncludeSystem
#include "ConfigToml.h"
#include "ConfigTomlSyntax.h"
#include "vpn/trusttunnel_tls_profiles.h"

#include <QRegularExpression>
#include <QStringList>

#include <optional>

namespace freetunnel {
using namespace toml_syntax;

// Empty and chrome are the core's default and are not written. "default" is stored
// and written as boringssl, the name the stable core uses for that profile.
static QString storedTlsProfile(const QString &profile)
{
    if (profile == QLatin1String("default"))
        return QStringLiteral("boringssl");
    return profile;
}

static QString tlsProfileForConfig(const QString &profile)
{
    const QString stored = storedTlsProfile(profile);
    if (stored.isEmpty() || stored == QLatin1String("chrome"))
        return {};
    return stored;
}

// Escape a value for a multi-line basic string (""" … """). Same job as
// tomlEsc(), minus the newline stripping a PEM block needs: escaping every quote
// means the content can never contain the """ that would close the string early
// and let a pasted "certificate" inject arbitrary TOML into the file the ROOT
// helper later parses.
static QString tomlEscMultiline(const QString &s) {
    QString o;
    o.reserve(s.size());
    for (const QChar &c : s) {
        if (c == QLatin1Char('\r'))
            continue; // CRLF from a pasted PEM: keep the \n, drop the \r
        if (c == QLatin1Char('\n')) {
            o += c;
            continue;
        }
        if (c < QChar(0x20) || c == QChar(0x7F))
            continue;
        if (c == QLatin1Char('\\') || c == QLatin1Char('"'))
            o += QLatin1Char('\\');
        o += c;
    }
    return o;
}

static QString listToTomlArray(const QStringList &values) {
    QStringList items;
    for (const QString &raw : values) {
        const QString v = raw.trimmed();
        if (!v.isEmpty())
            items << QStringLiteral("\"%1\"").arg(tomlEsc(v));
    }
    return items.join(QStringLiteral(", "));
}

static QString csvToTomlArray(const QString &csv) {
    return listToTomlArray(csv.split(',', Qt::SkipEmptyParts));
}

// clientRandomForCore / isValidClientRandom / splitDnsList live in
// ConfigTomlValues.cpp.

namespace {

// The parts of a dotted key, each as the core names it: `subscription.url` and
// `"subscription".url` are both subscription, url.
QStringList keyParts(const QString &key)
{
    QStringList parts;
    for (const QString &part : key.split(QLatin1Char('.')))
        parts << unquotedKey(part.trimmed());
    return parts;
}

// Whether a key, in the table it is in, sets a subscription address. As
// subscription_url: at the top, where the endpoint's export writes it, or in
// [endpoint], where it lands once that export is pasted under one. Or as the
// client's subscription table spelled as a key, which TOML allows just as well:
// `subscription = { url = ... }` or `subscription.url = ...` in [endpoint], and
// `endpoint.subscription.url = ...` at the top.
bool isSubscriptionKey(const QString &table, const QString &key)
{
    QStringList parts = keyParts(key);
    if (table.isEmpty()) {
        if (parts.first() == QLatin1String("subscription_url"))
            return true;
        if (parts.size() < 2 || parts.first() != QLatin1String("endpoint"))
            return false;
        parts.removeFirst();
    } else if (table != QLatin1String("endpoint")) {
        return false;
    }
    return parts.first() == QLatin1String("subscription")
            || parts.first() == QLatin1String("subscription_url");
}

// Whether a table is the client's [endpoint.subscription], or a table inside it.
// An array of them, [[endpoint.subscription]], is named "[endpoint.subscription]"
// by isTableHeader(), and counts as well.
bool isSubscriptionTable(QString name)
{
    if (name.startsWith(QLatin1Char('[')) && name.endsWith(QLatin1Char(']')))
        name = tableName(name.mid(1, name.size() - 2).trimmed());
    return name == QLatin1String("endpoint.subscription")
            || name.startsWith(QLatin1String("endpoint.subscription."));
}

// What withoutSubscription() keeps, one line at a time. A line inside a value
// that runs on goes or stays with the key that opened it.
class SubscriptionLineFilter {
public:
    bool keeps(const QString &line)
    {
        if (m_open.open()) {
            advanceOpenValue(m_open, line);
            return !m_dropTable && !m_dropKey;
        }
        QString name;
        if (isTableHeader(line, &name)) {
            m_table = name;
            m_dropTable = isSubscriptionTable(name);
            m_dropKey = false;
            m_removedAny = m_removedAny || m_dropTable;
            return !m_dropTable;
        }
        m_dropKey = !m_dropTable && isSubscriptionKey(m_table, keyOf(line));
        m_removedAny = m_removedAny || m_dropKey;
        advanceOpenValue(m_open, line);
        return !m_dropTable && !m_dropKey;
    }
    bool removedAny() const { return m_removedAny; }

private:
    QString m_table;
    bool m_dropTable = false;
    bool m_dropKey = false;
    bool m_removedAny = false;
    OpenValue m_open;
};

} // namespace

// Line by line, as splitTomlTables() reads tables, so everything else stays
// exactly as the file had it, comments included. A key that goes takes the rest
// of its value with it, however many lines that runs to.
QString withoutSubscription(const QString &toml, bool *removed)
{
    const bool finalNewline = toml.endsWith(QLatin1Char('\n'));
    QStringList lines = toml.split(QLatin1Char('\n'));
    if (finalNewline)
        lines.removeLast();
    QStringList kept;
    SubscriptionLineFilter filter;
    for (const QString &line : lines) {
        if (filter.keeps(line))
            kept << line;
    }
    if (removed)
        *removed = filter.removedAny();
    if (!filter.removedAny())
        return toml;
    QString out = kept.join(QLatin1Char('\n'));
    if (finalNewline && !out.isEmpty())
        out += QLatin1Char('\n');
    return out;
}

QString buildConfigToml(const ConfigToml &c, const QString &logLevel) {
    QString t;
    t += QStringLiteral("loglevel = \"%1\"\n").arg(logLevel);
    t += QStringLiteral("vpn_mode = \"general\"\n");
    t += QStringLiteral("killswitch_enabled = false\n");
    t += QStringLiteral("post_quantum_group_enabled = %1\n").arg(c.postQuantum ? "true" : "false");
    t += QStringLiteral("dns_upstreams = [%1]\n").arg(listToTomlArray(splitDnsList(c.dns)));
    t += c.extraRootKeys;
    t += QStringLiteral("\n[endpoint]\n");
    t += QStringLiteral("hostname = \"%1\"\n").arg(tomlEsc(c.hostname));
    t += QStringLiteral("addresses = [%1]\n").arg(csvToTomlArray(c.addresses));
    t += QStringLiteral("username = \"%1\"\n").arg(tomlEsc(c.username));
    if (!c.password.isEmpty())
        t += QStringLiteral("password = \"%1\"\n").arg(tomlEsc(c.password));
    t += QStringLiteral("client_random = \"%1\"\n").arg(tomlEsc(clientRandomForCore(c.clientRandom)));
    // Only when there is one: a stored config never has it (see the field).
    if (!c.clientRandomAuthKey.isEmpty())
        t += QStringLiteral("client_random_auth_key = \"%1\"\n").arg(tomlEsc(c.clientRandomAuthKey));
    const QString tlsProfile = tlsProfileForConfig(c.tlsProfile);
    if (!tlsProfile.isEmpty())
        t += QStringLiteral("tls_profile = \"%1\"\n").arg(tomlEsc(tlsProfile));
    t += QStringLiteral("custom_sni = \"%1\"\n").arg(tomlEsc(c.customSni));
    t += QStringLiteral("has_ipv6 = %1\n").arg(c.allowIpv6 ? "true" : "false");
    t += QStringLiteral("skip_verification = %1\n").arg(c.skipVerification ? "true" : "false");
    t += QStringLiteral("upstream_protocol = \"%1\"\n").arg(c.protocol == "http3" ? "http3" : "http2");
    t += QStringLiteral("anti_dpi = %1\n").arg(c.antiDpi ? "true" : "false");
    if (!c.certificate.trimmed().isEmpty())
        t += QStringLiteral("certificate = \"\"\"\n%1\n\"\"\"\n")
                     .arg(tomlEscMultiline(c.certificate.trimmed()));
    else
        t += QStringLiteral("certificate = \"\"\n");
    t += c.extraEndpointKeys;
    t += QStringLiteral("\n[listener.tun]\n");
    if (!c.tunSection.isEmpty()) {
        // The file already said how it wants to be routed. Overwriting that with
        // our defaults is how an imported config quietly lost its routing.
        t += c.tunSection;
    } else {
        t += QStringLiteral("bound_if = \"\"\nmtu_size = 1500\nchange_system_dns = true\n");
        t += QStringLiteral("included_routes = [\"0.0.0.0/0\", \"2000::/3\"]\n");
        t += QStringLiteral("excluded_routes = [\"0.0.0.0/8\", \"10.0.0.0/8\", \"169.254.0.0/16\", "
                            "\"172.16.0.0/12\", \"192.168.0.0/16\", \"224.0.0.0/3\"]\n");
    }
    t += c.extraSections;
    return t;
}

// The tun settings a file set with dotted keys, as `listener.tun.mtu_size = 1400`
// or `listener . "tun" . excluded_routes = [...]` at the root, or `tun.mtu_size =
// 1400` under [listener]: `prefix` is the parts that lead to the tun table from the
// table `body` is of. Each is written as the key of [listener.tun] it means, with a
// value that runs over several lines kept whole. They are not carried over where
// they were, where the [listener.tun] the rebuild writes would define the table a
// second time; moved, the file keeps the routing it asked for. An inline
// `listener.tun = { ... }` or `tun = { ... }` is not moved: it is dropped, and the
// defaults are written, as for a file that said nothing.
static QString dottedTunLines(const QString &body, const QStringList &prefix) {
    QString out;
    OpenValue open;
    bool moving = false;
    const qsizetype depth = prefix.size();
    const QStringList lines = body.split(QLatin1Char('\n'));
    for (const QString &line : lines) {
        if (open.open()) {
            if (moving)
                out += line + QLatin1Char('\n');
            advanceOpenValue(open, line);
            continue;
        }
        QList<int> starts;
        const QStringList parts = keyPartsOf(line, &starts);
        moving = parts.size() > depth && parts.mid(0, depth) == prefix;
        if (moving)
            out += line.mid(starts.at(depth)) + QLatin1Char('\n');
        advanceOpenValue(open, line);
    }
    return out;
}

// Carry over everything ConfigToml has no field for, so buildConfigToml() can put
// it back. Without this the round trip is lossy in a way nobody sees: the file
// still parses, still connects, and quietly routes differently.
static void carryOverUnknownTables(const QList<QPair<QString, QString>> &tables, ConfigToml &c) {
    // A file with a [listener.tun] header and dotted tun keys besides is one the
    // core refuses; the header is the one kept, wherever in the file it is.
    bool tunHeader = false;
    for (const auto &table : tables) {
        const QString &header = table.first;
        const QString &body = table.second;
        if (header.isEmpty()) {
            c.extraRootKeys = unknownKeyLines(body, knownRootKeys());
            if (!tunHeader)
                c.tunSection = normalizeBody(dottedTunLines(
                        body, {QStringLiteral("listener"), QStringLiteral("tun")}));
        } else if (header == QLatin1String("endpoint")) {
            c.extraEndpointKeys = unknownKeyLines(body, knownEndpointKeys());
        } else if (header == QLatin1String("listener.tun")) {
            c.tunSection = normalizeBody(body);
            tunHeader = true;
        } else if (header == QLatin1String("listener")) {
            // [listener] itself holds nothing else the core reads, but its
            // `tun.mtu_size = 1400` is [listener.tun]'s, spelled the other way.
            const QString moved = normalizeBody(dottedTunLines(body, {QStringLiteral("tun")}));
            if (!tunHeader && !moved.isEmpty())
                c.tunSection = moved;
        } else if (header.startsWith(QLatin1String("listener."))) {
            // Every other listener is left out. FreeTunnel runs the tunnel, and
            // buildConfigToml() always writes [listener.tun]: a [listener.socks]
            // kept beside it, as TrustTunnel's own client sets up a local proxy,
            // named two listeners, and the core refuses such a config outright.
        } else {
            c.extraSections += QStringLiteral("\n[%1]\n").arg(header) + normalizeBody(body);
        }
    }
}

namespace {

// Character by character rather than two chained replaces. The old pair ran \"
// first and \\ second, so a value ending in an escaped backslash was decoded by
// the wrong rule; and neither knew about \n, which is the only way a newline can
// appear in a single-line basic string — the spelling a certificate arrives in
// when the file did not come from here.
QString unescapeBasic(const QString &v)
{
    QString o;
    o.reserve(v.size());
    for (int i = 0; i < v.size(); ++i) {
        const QChar ch = v.at(i);
        if (ch != QLatin1Char('\\') || i + 1 >= v.size()) {
            o += ch;
            continue;
        }
        const QChar next = v.at(++i);
        switch (next.unicode()) {
        case 'n': o += QLatin1Char('\n'); break;
        case 't': o += QLatin1Char('\t'); break;
        case 'r': break; // a CR is not content anything here wants
        case '"': o += QLatin1Char('"'); break;
        case '\\': o += QLatin1Char('\\'); break;
        default: o += QLatin1Char('\\'); o += next; break; // leave the rest alone
        }
    }
    return o;
}

// Where a key's value starts in the body of one table: just past the `=` of the
// line that sets it, or -1 when the table does not set it.
//
// Per table, because the core reads each key from one table and no other. Read
// from anywhere in the file, another table's `password` - a SOCKS listener's -
// was taken for the server's, and once the real one had gone to the credential
// store it was the only one left, so it was stored over the VPN password on every
// connect. A key may also be indented, as TOML allows: only keys at the start of
// a line were found, and as keys the rebuild writes they were not carried over
// either, so an indented certificate came back empty, an indented address list
// failed the import, and an indented password was neither moved to the store nor
// used to connect. A line inside another key's multi-line value is stepped over,
// so a certificate's text cannot pass for a key, indented or not.
int valueStart(const QString &body, const char *key)
{
    OpenValue open;
    int pos = 0;
    const QStringList lines = body.split(QLatin1Char('\n'));
    for (const QString &line : lines) {
        if (!open.open() && keyOf(line) == QLatin1String(key))
            return pos + line.indexOf(QLatin1Char('=')) + 1;
        advanceOpenValue(open, line);
        pos += line.size() + 1;
    }
    return -1;
}

// `value` matched where `key`'s value starts in `body`, and nowhere else.
QRegularExpressionMatch matchValue(const QString &body, const char *key, const QRegularExpression &value)
{
    const int at = valueStart(body, key);
    if (at < 0)
        return QRegularExpressionMatch();
    return value.match(body, at, QRegularExpression::NormalMatch,
                       QRegularExpression::AnchorAtOffsetMatchOption);
}

// A value written as a block, """...""" or '''...''', on one line or several.
// Tried before the one-line spellings, which match the first two quotes of the
// three and read an empty string: `password = """secret"""` lost the password,
// which the rewrite then dropped from the file. A newline straight after the
// opening quotes is not part of the value, as in TOML, and neither is one
// straight before the closing quotes, which this editor writes there.
std::optional<QString> readBlock(const QString &table, const char *key)
{
    static const QRegularExpression basicOpen(QStringLiteral("\\s*\"\"\"\\n?"));
    const auto bm = matchValue(table, key, basicOpen);
    // It closes where every other reader here says it does (endOfOpenMultiline),
    // past any \". Same unescaping as the quoted fields: buildConfigToml()
    // escapes quotes and backslashes in the block, and a PEM (which has neither)
    // still round trips byte for byte.
    if (bm.hasMatch()) {
        OpenValue open;
        open.basic = true;
        const int start = bm.capturedEnd();
        const int end = endOfOpenMultiline(&open, table, start);
        if (!open.basic) {
            QString text = table.mid(start, end - 3 - start);
            if (text.endsWith(QLatin1Char('\n')))
                text.chop(1);
            return unescapeBasic(text);
        }
    }
    static const QRegularExpression literalBlock(
            QStringLiteral("\\s*'''\\n?(.*?)\\n?'''"),
            QRegularExpression::DotMatchesEverythingOption);
    const auto lm = matchValue(table, key, literalBlock);
    // A literal block is literal: no escape is processed inside one.
    if (lm.hasMatch())
        return lm.captured(1);
    return std::nullopt;
}

// Every spelling of a TOML string. This editor writes "...", but a file it did
// not write is free to use '...', where nothing is an escape, or either kind of
// block. Reading one of those as "absent" did not merely skip it: these are keys
// the rebuild writes itself, so the value it could not read was replaced with an
// empty one and the config was emptied in place.
QString readString(const QString &table, const char *key)
{
    if (const std::optional<QString> block = readBlock(table, key))
        return *block;
    static const QRegularExpression basic(QStringLiteral("\\s*\"((?:[^\"\\\\]|\\\\.)*)\""));
    const auto bm = matchValue(table, key, basic);
    if (bm.hasMatch())
        return unescapeBasic(bm.captured(1));
    static const QRegularExpression literal(QStringLiteral("\\s*'([^']*)'"));
    const auto lm = matchValue(table, key, literal);
    return lm.hasMatch() ? lm.captured(1) : QString();
}

// Where the array opened at `start` closes, or -1 when it never does. Quoted
// items and comments are stepped over so a bracket inside either does not count.
int endOfArray(const QString &toml, int start)
{
    const int n = toml.size();
    int depth = 1;
    int i = start;
    while (i < n && depth > 0) {
        const QChar ch = toml.at(i);
        if (ch == QLatin1Char('"') || ch == QLatin1Char('\'')) {
            const QChar quote = ch;
            ++i;
            while (i < n && toml.at(i) != quote) {
                if (quote == QLatin1Char('"') && toml.at(i) == QLatin1Char('\\'))
                    ++i;
                ++i;
            }
            ++i;
            continue;
        }
        if (ch == QLatin1Char('#')) {
            while (i < n && toml.at(i) != QLatin1Char('\n'))
                ++i;
            continue;
        }
        if (ch == QLatin1Char('['))
            ++depth;
        else if (ch == QLatin1Char(']'))
            --depth;
        ++i;
    }
    return depth == 0 ? i - 1 : -1;
}

// An array as the CSV the form holds, from the opening [ to the ] that matches
// it, however many lines that takes. A provider formats an array one entry per
// line as readily as on one, and the single-line read that was here returned
// nothing for the other spelling — which, for `addresses`, is the whole config.
QString readArray(const QString &table, const char *key)
{
    static const QRegularExpression open(QStringLiteral("\\s*\\["));
    const auto m = matchValue(table, key, open);
    if (!m.hasMatch())
        return QString();
    const int start = m.capturedEnd();
    const int close = endOfArray(table, start);
    if (close < 0)
        return QString();
    static const QRegularExpression item(
            QStringLiteral("\"((?:[^\"\\\\]|\\\\.)*)\"|'([^']*)'"));
    QStringList out;
    auto it = item.globalMatch(table.mid(start, close - start));
    while (it.hasNext()) {
        const auto im = it.next();
        out << (im.capturedStart(1) >= 0 ? unescapeBasic(im.captured(1)) : im.captured(2));
    }
    return out.join(QStringLiteral(", "));
}

// Read on the flag's own line only (see valueStart), so a `true`/`false` token
// sitting inside the certificate block or a comment can't flip a flag
// (skip_verification in particular is security-significant — it disables server
// cert checking).
bool readBool(const QString &table, const char *key, bool dflt)
{
    static const QRegularExpression re(QStringLiteral("\\s*(true|false)\\b"));
    const auto m = matchValue(table, key, re);
    return m.hasMatch() ? (m.captured(1) == QLatin1String("true")) : dflt;
}

// The body of the first table of that name; the root is the one with none.
QString tableBody(const QList<QPair<QString, QString>> &tables, const QString &name)
{
    for (const auto &table : tables) {
        if (table.first == name)
            return table.second;
    }
    return QString();
}

// The endpoint's password, or failing that one left at the root, where 1.2.2 put
// it when it missed a header with a comment after it (see isTableHeader). It is
// still the password: it goes to the credential store like any other, and the
// rewrite that follows does not carry it over (see knownRootKeys).
QString readPassword(const QString &root, const QString &endpoint)
{
    const QString own = readString(endpoint, "password");
    return own.isEmpty() ? readString(root, "password") : own;
}

// The DNS list where the core looks for it: [endpoint] first, and the root only
// when the endpoint has no list. TrustTunnel's own template puts it in [endpoint];
// this editor writes it at the root, which the core reads next, so the endpoint's
// copy is not carried over (see knownEndpointKeys) and the list written back is
// the one the core uses. Kept, it would have overridden any change made here.
QString readDns(const QString &root, const QString &endpoint)
{
    static const QRegularExpression list(QStringLiteral("\\s*\\["));
    const bool own = matchValue(endpoint, "dns_upstreams", list).hasMatch();
    return readArray(own ? endpoint : root, "dns_upstreams");
}

// A config imported from a link by 1.2.2 or earlier has the mask under a key of
// its own, which the core never read: the connection went out without it. Joined
// back on here, which is also the path to the core, so such a config works again
// without being opened. A mask with no prefix had nothing to mask and is dropped,
// as the core effectively did.
QString readClientRandom(const QString &endpoint)
{
    const QString prefix = readString(endpoint, "client_random");
    const QString mask = readString(endpoint, "client_random_mask").trimmed();
    if (!mask.isEmpty() && !prefix.trimmed().isEmpty() && !prefix.contains(QLatin1Char('/')))
        return clientRandomForCore(prefix.trimmed() + QLatin1Char('/') + mask);
    return clientRandomForCore(prefix);
}

} // namespace

// Each key from the table the core reads it from (see valueStart).
//
// Without a subscription address. The import leaves it out before a file is
// stored; this is for a config that holds one anyway, as one imported by 1.2.3 or
// earlier can. Carried over, it would be written back on every rewrite, VPN
// password and all, and the core this app runs does nothing with it.
ConfigToml parseConfigToml(const QString &toml) {
    ConfigToml c;
    const QList<QPair<QString, QString>> tables = splitTomlTables(withoutSubscription(toml));
    const QString root = tableBody(tables, QString());
    const QString endpoint = tableBody(tables, QStringLiteral("endpoint"));
    c.hostname = readString(endpoint, "hostname");
    c.addresses = readArray(endpoint, "addresses");
    c.username = readString(endpoint, "username");
    c.password = readPassword(root, endpoint);
    c.protocol = readString(endpoint, "upstream_protocol");
    if (c.protocol.isEmpty())
        c.protocol = QStringLiteral("http2");
    c.dns = readDns(root, endpoint);
    c.postQuantum = readBool(root, "post_quantum_group_enabled", true);
    c.customSni = readString(endpoint, "custom_sni");
    c.clientRandom = readClientRandom(endpoint);
    c.clientRandomAuthKey = readString(endpoint, "client_random_auth_key").trimmed();
    c.tlsProfile = storedTlsProfile(readString(endpoint, "tls_profile"));
    c.allowIpv6 = readBool(endpoint, "has_ipv6", true);
    c.skipVerification = readBool(endpoint, "skip_verification", false);
    c.antiDpi = readBool(endpoint, "anti_dpi", false);
    // In every spelling (see readString): the rebuild writes it itself, so one it
    // could not read was written back empty, and the pinned trust anchor was gone.
    c.certificate = readString(endpoint, "certificate");

    carryOverUnknownTables(tables, c);
    return c;
}

// From [endpoint] alone, where the core reads its keys (see valueStart). The same
// text parseConfigToml() puts in clientRandomAuthKey, for a caller that has only
// the file and wants to say what it holds before anything is parsed or stored.
QString endpointClientRandomAuthKey(const QString &toml)
{
    const QList<QPair<QString, QString>> tables = splitTomlTables(toml);
    return readString(tableBody(tables, QStringLiteral("endpoint")), "client_random_auth_key").trimmed();
}

TunSection readTunSection(const QString &toml)
{
    // parseConfigToml collects the same table from nested and dotted TOML keys.
    const QString body = parseConfigToml(toml).tunSection;
    TunSection result;
    result.present = !body.isEmpty();
    if (result.present) {
        result.includedRoutes = readArray(body, "included_routes").split(QStringLiteral(", "), Qt::SkipEmptyParts);
        result.excludedRoutes = readArray(body, "excluded_routes").split(QStringLiteral(", "), Qt::SkipEmptyParts);
        result.changeSystemDns = readBool(body, "change_system_dns", true);
    }
    return result;
}

QString endpointTlsProfile(const QString &toml)
{
    const QList<QPair<QString, QString>> tables = splitTomlTables(toml);
    return readString(tableBody(tables, QStringLiteral("endpoint")), "tls_profile");
}

namespace {

// Whether a line sets a key of another table without its header, as a dotted
// key does: `endpoint.hostname = ...` or `"endpoint".hostname = ...`. A dot or
// an = inside a quoted part is part of that part's name, so `"a.b" = 1` sets a
// key at the top, and `"a=b".c = 1` sets c in the table a=b. keyOf() splits at
// the first =, quoted or not, and so read that line's key as `"a`, with no dot.
bool setsADottedKey(const QString &line)
{
    bool dotted = false;
    int i = 0;
    while (i < line.size()) {
        const QChar c = line.at(i);
        if (c == QLatin1Char('='))
            return dotted;
        if (c == QLatin1Char('#'))
            return false;
        if (c == QLatin1Char('"') || c == QLatin1Char('\'')) {
            i = endOfQuoted(line, i);
            continue;
        }
        dotted = dotted || c == QLatin1Char('.');
        ++i;
    }
    return false;
}

// The endpoint's export, as parseEndpointExport() tells one: no table of any
// kind, and a server's four keys at the top. A table can be a header, a dotted
// key or an inline table anywhere, an array of them included, which Android
// refuses as well. Only a { at the start of a value was counted before, so
// `x = [{ ... }]` passed. A line inside a value that runs on is stepped over,
// and so is a string, so neither a certificate's text nor a brace in quotes
// counts.
bool isEndpointExport(const QString &toml)
{
    if (splitTomlTables(toml).size() != 1)
        return false;
    OpenValue open;
    const QStringList lines = toml.split(QLatin1Char('\n'));
    for (const QString &line : lines) {
        if (!open.open() && setsADottedKey(line))
            return false;
        advanceOpenValue(open, line);
    }
    if (open.inlineTable)
        return false;
    for (const char *key : {"hostname", "addresses", "username", "password"}) {
        if (valueStart(toml, key) < 0)
            return false;
    }
    return true;
}

} // namespace

// Read from under [endpoint], where the endpoint means its keys to go, so each is
// read as a client config's is, in every spelling, and the subscription address
// is left out as it is from any config.
std::optional<EndpointExport> parseEndpointExport(const QString &toml)
{
    if (!isEndpointExport(toml))
        return std::nullopt;
    EndpointExport out;
    const QString whole = QStringLiteral("[endpoint]\n") + toml;
    const QString wrapped = withoutSubscription(whole, &out.subscription);
    // With no table and no dotted key in an export, subscription_url is the one
    // way it can name the address.
    if (out.subscription)
        out.subscriptionUrl =
                readString(tableBody(splitTomlTables(whole), QStringLiteral("endpoint")), "subscription_url").trimmed();
    out.config = parseConfigToml(wrapped);
    const QString body = tableBody(splitTomlTables(wrapped), QStringLiteral("endpoint"));
    // The endpoint's name for the client random. A file written by hand may use
    // the client's own, which parseConfigToml() has read already.
    const QString prefix = readString(body, "client_random_prefix");
    if (!prefix.trimmed().isEmpty())
        out.config.clientRandom = prefix;
    out.name = readString(body, "name").trimmed();
    out.clientRandomAuthKey = readString(body, "client_random_auth_key").trimmed();
    // What the export holds besides the server is not carried over, as a link's
    // unknown tags are not: the export is imported as the link with the same
    // server would be. With no table in it, all of that is under [endpoint] now,
    // the export's own keys among it.
    out.config.extraEndpointKeys.clear();
    return out;
}

namespace {

// What withCertificatesOnly() writes for each line, as withoutSubscription()
// reads them. Every [endpoint] certificate is read whole, however many lines its
// value runs to, and written back with only its certificates, or as it was when
// it held nothing else; every other line stays. Every one, not only the one
// parseConfigToml() reads: a file that sets the key twice, or has two [endpoint]
// tables, is one the core refuses, but the copy stored here would still have
// kept a private key that the second one held.
class CertificateLineRewriter {
public:
    void add(const QString &line, QStringList *out)
    {
        QString name;
        if (!m_open.open()) {
            if (isTableHeader(line, &name)) {
                m_table = name;
                *out << line;
                return;
            }
            m_inCertificate = m_table == QLatin1String("endpoint") && keyOf(line) == QLatin1String("certificate");
        }
        if (m_inCertificate)
            m_value << line;
        else
            *out << line;
        advanceOpenValue(m_open, line);
        if (m_inCertificate && !m_open.open())
            flush(out);
    }
    // A certificate whose value is still open where the text ends.
    void finish(QStringList *out)
    {
        if (m_inCertificate)
            flush(out);
    }
    bool trimmedAny() const { return m_trimmedAny; }

private:
    // The kept certificates are written as buildConfigToml() writes one.
    void flush(QStringList *out)
    {
        bool dropped = false;
        const QString kept =
                certificatesOnly(readString(m_value.join(QLatin1Char('\n')), "certificate"), &dropped).trimmed();
        if (!dropped)
            *out << m_value;
        else if (kept.isEmpty())
            *out << QStringLiteral("certificate = \"\"");
        else
            *out << QStringLiteral("certificate = \"\"\"\n%1\n\"\"\"").arg(tomlEscMultiline(kept));
        m_trimmedAny = m_trimmedAny || dropped;
        m_value.clear();
        m_inCertificate = false;
    }

    QString m_table;
    bool m_inCertificate = false;
    bool m_trimmedAny = false;
    QStringList m_value;
    OpenValue m_open;
};

} // namespace

// Line by line, so a file the user wrote keeps its comments and layout.
QString withCertificatesOnly(const QString &toml, bool *trimmed)
{
    const bool finalNewline = toml.endsWith(QLatin1Char('\n'));
    QStringList lines = toml.split(QLatin1Char('\n'));
    if (finalNewline)
        lines.removeLast();
    QStringList out;
    CertificateLineRewriter rewriter;
    for (const QString &line : lines)
        rewriter.add(line, &out);
    rewriter.finish(&out);
    if (trimmed)
        *trimmed = rewriter.trimmedAny();
    if (!rewriter.trimmedAny())
        return toml;
    QString result = out.join(QLatin1Char('\n'));
    if (finalNewline)
        result += QLatin1Char('\n');
    return result;
}
} // namespace freetunnel
