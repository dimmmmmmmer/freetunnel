// cppcheck-suppress-file missingIncludeSystem
#include "core/NetworkRules.h"
#include "core/LinuxDefaultRoute.h"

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

static QString defaultDevice(bool ipv6)
{
    QFile file(ipv6 ? QStringLiteral("/proc/net/ipv6_route") : QStringLiteral("/proc/net/route"));
    if (!file.open(QIODevice::ReadOnly)) return {};
    return linuxPhysicalDefault(file.readAll(), ipv6);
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
    if (type != Transport::Wifi) return {type, name + active.path(), {}};
    // ActiveConnection paths are transient. A saved NetworkManager connection
    // has the same UUID after the access point drops and comes back.
    const auto uuid = property(active.path(), QStringLiteral(".Connection.Active"), QStringLiteral("Uuid")).toString();
    const auto ssid = readName || uuid.isEmpty() ? wifiName(device) : QString{};
    return {type, name + (uuid.isEmpty() ? active.path() : uuid), ssid, !uuid.isEmpty() || !ssid.isEmpty()};
}

} // namespace freetunnel
