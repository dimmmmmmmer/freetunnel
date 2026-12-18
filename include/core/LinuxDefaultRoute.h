// cppcheck-suppress-file missingIncludeSystem
#pragma once

#include "NetBind.h"

namespace freetunnel {

inline bool isDefaultRoute(const QList<QByteArray> &fields, bool ipv6)
{
    if (fields.size() < 10) return false;
    const auto flags = fields[ipv6 ? 8 : 3].toUInt(nullptr, 16);
    if (!(flags & 1U) || (flags & 0x200U)) return false; // down or reject
    if (ipv6) return fields[1] == "00" && fields[3] == "00";
    return fields[1] == "00000000" && fields[7] == "00000000";
}

// VPNs replace the preferred route, so select a physical default even when it
// has a higher metric. Do not select an arbitrary LAN adapter without a route.
inline QString linuxPhysicalDefault(const QByteArray &routes, bool ipv6)
{
    QString best;
    quint64 metric = 0;
    const auto lines = routes.split('\n');
    for (const auto &line : lines) {
        const auto fields = line.simplified().split(' ');
        if (!isDefaultRoute(fields, ipv6)) continue;
        const auto name = QString::fromUtf8(ipv6 ? fields.last() : fields.first());
        if (interfaceIsVirtual(name) || name == QLatin1String("lo")) continue;
        const auto cost = ipv6 ? fields[5].toUInt(nullptr, 16) : fields[6].toUInt();
        if (best.isEmpty() || cost < metric) {
            best = name;
            metric = cost;
        }
    }
    return best;
}

} // namespace freetunnel
