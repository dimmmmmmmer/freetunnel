// cppcheck-suppress-file missingIncludeSystem
#pragma once

// Pure, core-independent generation/parsing of the client config TOML, so the
// create/edit round-trip can be unit-tested without the VPN core. addresses and
// dns are comma-separated strings (as entered in the form).

#include <QByteArray>
#include <QString>
#include <QStringList>

#include <optional>

namespace freetunnel {

struct ConfigToml {
    QString name;
    QString hostname;
    QString addresses;   // CSV of host:port
    QString username;
    QString password;
    QString protocol = QStringLiteral("http2"); // "http2" | "http3"
    QString dns;         // CSV of DNS upstreams
    QString customSni;
    QString clientRandom;
    // client_random_auth_key (core 1.3), whole bytes of hex; "" is no key. A secret
    // like the password: the credential store holds it, never the stored config
    // (migrateConfigPassword moves it out), and buildConfigToml() writes it only
    // when this is set, which is for the connect path and for an export.
    QString clientRandomAuthKey;
    // Per connection. Empty or "chrome" is the core's default and is not written.
    // "default" is accepted on read as the deprecated alias of "boringssl".
    QString tlsProfile;
    QString certificate; // PEM body, optional
    bool allowIpv6 = true;
    bool skipVerification = false; // accept the server's TLS cert without validation
    bool antiDpi = false;          // enable the core's anti-DPI obfuscation
    // post_quantum_group_enabled, as the file has it. The editor has no switch for
    // it, but a config may turn it off, and every rewrite turned it back on - the
    // connect path's included, so the core never saw the file's setting.
    bool postQuantum = true;

    // Everything in the file that this editor does not itself generate, kept
    // verbatim so a round trip does not throw it away.
    //
    // A config is rewritten more often than it looks: migrateConfigPassword()
    // parses and rebuilds every config on import, so a provider's .toml used to
    // lose its routing and any section this struct has no field for the moment it
    // was added — silently, with the file on disk still looking like a valid
    // config. These carry that content back out through buildConfigToml().
    QString tunSection;         // [listener.tun] body; empty = write the defaults
    QString extraRootKeys;      // unknown keys before the first table
    QString extraEndpointKeys;  // unknown keys inside [endpoint]
    QString extraSections;      // whole tables other than [endpoint] and [listener.*]
};

// Render a ConfigToml to the client TOML format.
QString buildConfigToml(const ConfigToml &c, const QString &logLevel = QStringLiteral("info"));

// Parse a client TOML back into a ConfigToml (endpoint fields only). A
// subscription address is not carried over (see withoutSubscription), so no
// rewrite of a config puts one back on disk.
ConfigToml parseConfigToml(const QString &toml);

// What a config's [listener.tun] says about routing, as the core reads it.
struct TunSection {
    bool present = false;        // the file has a [listener.tun] table
    QStringList includedRoutes;  // included_routes
    QStringList excludedRoutes;  // excluded_routes
    bool changeSystemDns = true; // change_system_dns, the core's default when absent
};

TunSection readTunSection(const QString &toml);

// The text without the subscription address a TrustTunnel 1.3 config can carry,
// and nothing else changed: the endpoint's export writes it as `subscription_url`
// at the top, which lands in [endpoint] once pasted under it, and TrustTunnel's
// client as an [endpoint.subscription] table. The address holds the VPN password
// in plain text, and FreeTunnel cannot use it yet. *removed says whether there was
// one; the text comes back as it was when there was not.
QString withoutSubscription(const QString &toml, bool *removed = nullptr);

// What the TOML file a TrustTunnel endpoint exports for a client holds. The
// endpoint writes the server's keys at the top, with no [endpoint] table, and
// means the text to be pasted under one; it adds `name`, `client_random_prefix`
// (the client random, which a client config calls `client_random`),
// `client_random_auth_key` and `subscription_url`.
struct EndpointExport {
    ConfigToml config;           // the server, as read from under [endpoint]; no extra keys
    QString name;                // trimmed; the endpoint writes "" when it has none
    QString clientRandomAuthKey; // trimmed; "" is no key
    bool subscription = false;   // it had a subscription address, which is not kept
    // That address, userinfo and all, for the subscription flow to take with the
    // user's consent (Backend, experimental/subscriptions). In memory only: it is in
    // no field of config, so nothing written from the export carries it.
    QString subscriptionUrl;
};

// The export the text is, or nothing when it is not one. It is one only when it
// has no table at all - no table header, no dotted key and no inline table
// anywhere, an array of them included - and sets hostname, addresses, username
// and password at the top. The core reads its server from [endpoint] alone, and
// every way of writing one - a header, a quoted header, dotted keys, an inline
// table - fails this, so no client config is taken for an export.
std::optional<EndpointExport> parseEndpointExport(const QString &toml);

// The client_random_auth_key the config's [endpoint] sets, trimmed, or empty when
// it sets none. The endpoint's export always writes the key, as "" when its server
// does not use one, so empty is the ordinary case and means no key.
QString endpointClientRandomAuthKey(const QString &toml);

// The tls_profile the config's [endpoint] sets, as written (not trimmed: the core
// compares it as it is), or empty when it sets none or sets something that is not
// a string, which the core leaves alone. Core 1.3 refuses the whole config for a
// name it does not know (include/vpn/trusttunnel_tls_profiles.h), and the config
// editor has no field for the key, so a file's is kept as it came.
QString endpointTlsProfile(const QString &toml);

// Whether a client random auth key is one the core can use: empty (no key), or
// whole bytes in hex. The core decodes the text itself and, when it cannot (an
// odd digit out, a character that is not hex), quietly connects without a key,
// which a server that checks one answers by turning the client away with nothing
// to say why. So a key is checked here, wherever one is accepted, and refused
// when it is not. No upper bound: the core sets none (it feeds the bytes to an
// HKDF), and a limit here could turn away a key the server's operator may use.
bool isValidClientRandomAuthKey(const QString &value);

// Whether one entry of an address list names a host and a port, as "host:port"
// and "[v6]:port" do: something before its last colon once it is trimmed, and a
// port from 1 to 65535 after it. The config editor checks each entry of its list
// with this, and a subscription its one address, so both take the same addresses.
bool isValidEndpointAddress(const QString &address);

// A client random as the core reads it, from the one `client_random` key:
// "prefix" or "prefix/mask", in hex. The core splits at the slash itself and has
// no key for the mask alone, and it refuses the whole config when the slash is
// followed by nothing, so an empty mask is dropped here (however many slashes
// it took), and so is a mask with no prefix in front of it, which masks nothing.
QString clientRandomForCore(const QString &value);

// Whether the core can use a client random as it is written: empty, or a prefix
// and an optional /mask, each whole bytes in hex and at most 32 of them, the size
// of a TLS client random. The core decodes each part as bytes and quietly does
// without one it cannot decode - an odd digit out is enough - and uses no more
// than 32 bytes. The config editor and link import both check with this.
bool isValidClientRandom(const QString &value);

// The DNS servers in a list as the editor takes it, one per entry, separated by
// commas, semicolons or spaces. Validation and everything written from the list
// have to agree on this: split on commas alone, "1.1.1.1 8.8.8.8" passed the
// check and went to the core as one server, which core 1.1.5 refused to connect
// with and 1.1.7 takes, leaving the tunnel up with no DNS.
QStringList splitDnsList(const QString &dns);

// Where the DER element starting at `pos` ends, or -1 when the bytes there are
// not one with that tag: a single tag byte, then a length that is either one
// short byte or a count byte followed by that many big-endian length bytes, at
// most four. *contentStart, when given, is where its content begins. A link's
// certificates (tag 0x08) are SEQUENCEs, 0x30, one after another.
int derElementEnd(const QByteArray &der, int pos, unsigned char tag = 0x30, int *contentStart = nullptr);

// Whether the bytes are one DER element with the outer shape of an X.509
// certificate, filling them exactly: SEQUENCE { SEQUENCE, SEQUENCE, BIT STRING },
// in that order and nothing after. A private key is a SEQUENCE as well, so a
// whole SEQUENCE is not enough to tell one from a certificate; this shape is.
bool isCertificateDer(const QByteArray &der);

// The certificates of a PEM text, and nothing else. A block is kept, exactly as
// written, when its label is CERTIFICATE (or X509 CERTIFICATE, which OpenSSL
// reads as well), its body is base64 and it decodes to one or more certificates,
// one after another (isCertificateDer), as FreeTunnel 1.1.9 and earlier wrote a
// link's chain. Anything else is left out: a private key above all, which
// a file that combines the certificate with its key carries beside it, but also
// another label, a damaged block and any text outside the blocks. *dropped says
// whether there was any. The text comes back as it was when there was not;
// otherwise it is the kept blocks, one after another, or empty when none is left.
QString certificatesOnly(const QString &pem, bool *dropped = nullptr);

// The DER of the blocks certificatesOnly() keeps, one after another, as a link's
// tag 0x08 carries them.
QByteArray certificatesDer(const QString &pem, bool *dropped = nullptr);

// The text with only the certificates left in its [endpoint] certificate (see
// certificatesOnly), each one should the file set it twice, and nothing else
// changed: the key's lines are replaced, and every other line stays as the file
// had it, comments included. *trimmed says whether anything was left out; the
// text comes back as it was when nothing was.
QString withCertificatesOnly(const QString &toml, bool *trimmed = nullptr);

} // namespace freetunnel
