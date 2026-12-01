// cppcheck-suppress-file missingIncludeSystem
#pragma once

// Choose a fresh private address for each new tunnel, outside connected subnets.

#include <QHostAddress>
#include <QList>
#include <QNetworkInterface>
#include <QPair>
#include <QRandomGenerator>
#include <QString>

#include <algorithm>

namespace freetunnel::tun_address {

using Subnet = QPair<QHostAddress, int>; // network address, prefix length

// The networks of every interface that is up, loopback included.
inline QList<Subnet> subnetsInUse()
{
    QList<Subnet> out;
    const QList<QNetworkInterface> interfaces = QNetworkInterface::allInterfaces();
    for (const QNetworkInterface &iface : interfaces) {
        if (!iface.flags().testFlag(QNetworkInterface::IsUp))
            continue;
        const QList<QNetworkAddressEntry> entries = iface.addressEntries();
        for (const QNetworkAddressEntry &entry : entries) {
            if (entry.ip().isNull() || entry.prefixLength() < 0)
                continue;
            QHostAddress ip = entry.ip();
            ip.setScopeId(QString());
            out.append({ip, entry.prefixLength()});
        }
    }
    return out;
}

inline bool isInUse(const QHostAddress &candidate, const QList<Subnet> &inUse)
{
    return std::any_of(inUse.cbegin(), inUse.cend(), [&candidate](const Subnet &subnet) {
        return subnet.first.protocol() == candidate.protocol()
                && candidate.isInSubnet(subnet.first, subnet.second);
    });
}

inline QString pickIpv4(const QList<Subnet> &inUse, QRandomGenerator &rng)
{
    // Try all three RFC 1918 ranges. Corporate networks can occupy an entire /8.
    const quint32 starts[] = {0x0a000000u, 0xac100000u, 0xc0a80000u};
    const quint32 masks[] = {0x00ffff00u, 0x000fff00u, 0x0000ff00u};
    for (int range = 0; range < 3; ++range) {
        for (int attempt = 0; attempt < 64; ++attempt) {
            const quint32 host = (rng.generate() & masks[range]) | rng.bounded(2u, 254u);
            const QHostAddress candidate(starts[range] | host);
            if (!isInUse(candidate, inUse))
                return candidate.toString();
        }
    }
    return {};
}

// fdXX:XXXX:XXXX:XXXX:XXXX:XXXX:XXXX:XXXX: RFC 4193's random global ID, a
// random subnet and a random interface ID, never all-zero. An empty string when
// nothing free turned up.
inline QString pickIpv6(const QList<Subnet> &inUse, QRandomGenerator &rng)
{
    for (int attempt = 0; attempt < 64; ++attempt) {
        Q_IPV6ADDR bytes{};
        bytes[0] = 0xfd;
        for (int i = 1; i < 16; ++i)
            bytes[i] = static_cast<quint8>(rng.bounded(256u));
        if (bytes[15] == 0)
            bytes[15] = 1;
        const QHostAddress candidate(bytes);
        if (!isInUse(candidate, inUse))
            return candidate.toString();
    }
    return {};
}

} // namespace freetunnel::tun_address
