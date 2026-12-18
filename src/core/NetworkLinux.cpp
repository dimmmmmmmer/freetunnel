// cppcheck-suppress-file missingIncludeSystem
#include "core/NetworkRules.h"
#include "core/NetBind.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusReply>
#include <QDBusVariant>
#include <QFile>
#include <QFileInfo>
#include <QNetworkInterface>

namespace freetunnel {

static const QString service = QStringLiteral("org.freedesktop.NetworkManager");

static QVariant property(const QString &path, const QString &interface, const QString &name)
{
    if (path.isEmpty() || path == QLatin1String("/")) return {};
    auto call = QDBusMessage::createMethodCall(service, path, QStringLiteral("org.freedesktop.DBus.Properties"),
                                               QStringLiteral("Get"));
    call << service + interface << name;
    const QDBusReply<QDBusVariant> reply = QDBusConnection::systemBus().call(call, QDBus::Block, 1000);
    return reply.isValid() ? reply.value().variant() : QVariant{};
}

static QString devicePath(const QString &name)
{
    auto call = QDBusMessage::createMethodCall(service, QStringLiteral("/org/freedesktop/NetworkManager"),
                                               service, QStringLiteral("GetDeviceByIpIface"));
    call << name;
    const QDBusReply<QDBusObjectPath> reply = QDBusConnection::systemBus().call(call, QDBus::Block, 1000);
    return reply.isValid() ? reply.value().path() : QString{};
}

static QString wifiName(const QString &device)
{
    const auto ap = property(device, QStringLiteral(".Device.Wireless"), QStringLiteral("ActiveAccessPoint"))
                            .value<QDBusObjectPath>();
    return wifiNameFromBytes(property(ap.path(), QStringLiteral(".AccessPoint"), QStringLiteral("Ssid")).toByteArray());
}

static Transport transport(const QNetworkInterface &adapter, const QString &device)
{
    const QString name = adapter.name();
    // NMDeviceType 8 is a modem. Its data interface can look like Ethernet to Qt.
    const auto type = property(device, QStringLiteral(".Device"), QStringLiteral("DeviceType")).toUInt();
    if (type == 8 || name.startsWith(QLatin1String("wwan")) || name.startsWith(QLatin1String("rmnet")))
        return Transport::Mobile;
    if (type == 2 || adapter.type() == QNetworkInterface::Wifi
        || QFileInfo::exists(QStringLiteral("/sys/class/net/") + name + QStringLiteral("/wireless")))
        return Transport::Wifi;
    if (type == 1 || adapter.type() == QNetworkInterface::Ethernet)
        return Transport::Ethernet;
    return Transport::Unknown;
}

// VPNs replace the preferred route, so select a physical default even when it
// has a higher metric. Do not select an arbitrary LAN adapter without a route.
static QString defaultDevice(bool ipv6)
{
    QFile file(ipv6 ? QStringLiteral("/proc/net/ipv6_route") : QStringLiteral("/proc/net/route"));
    if (!file.open(QIODevice::ReadOnly)) return {};
    QString best;
    quint64 metric = 0;
    const auto lines = file.readAll().split('\n');
    for (const auto &line : lines) {
        const auto fields = line.simplified().split(' ');
        if (fields.size() < 10) continue;
        if (ipv6 ? fields[1] != "00" : (fields[1] != "00000000" || fields[7] != "00000000")) continue;
        const auto name = QString::fromUtf8(ipv6 ? fields.last() : fields.first());
        if (interfaceIsVirtual(name) || name == QLatin1String("lo")) continue;
        const auto flags = fields[ipv6 ? 8 : 3].toUInt(nullptr, 16);
        if (!(flags & 1U) || (flags & 0x200U)) continue; // down or reject
        const auto cost = ipv6 ? fields[5].toUInt(nullptr, 16) : fields[6].toUInt();
        if (best.isEmpty() || cost < metric) {
            best = name;
            metric = cost;
        }
    }
    return best;
}

NetworkLink currentNetwork(bool readName)
{
    QString name = defaultDevice(false);
    if (name.isEmpty()) name = defaultDevice(true);
    if (name.isEmpty()) return {Transport::Offline, {}, {}};
    const auto adapter = QNetworkInterface::interfaceFromName(name);
    if (!adapter.isValid() || !adapter.flags().testFlag(QNetworkInterface::IsRunning)) return {};
    const auto device = devicePath(name);
    const auto type = transport(adapter, device);
    const auto active = property(device, QStringLiteral(".Device"), QStringLiteral("ActiveConnection"))
                                .value<QDBusObjectPath>();
    return {type, name + active.path(), type == Transport::Wifi && readName ? wifiName(device) : QString{}};
}

} // namespace freetunnel
