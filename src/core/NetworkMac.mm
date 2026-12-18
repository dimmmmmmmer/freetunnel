#include "core/NetworkRules.h"

#import <CoreLocation/CoreLocation.h>
#import <CoreWLAN/CoreWLAN.h>
#import <SystemConfiguration/SystemConfiguration.h>

namespace freetunnel {

void requestWifiAccess()
{
    // Only on a user gesture in the dialog. Never prompt on login or in the tray.
    static CLLocationManager *manager = [[CLLocationManager alloc] init];
    if (manager.authorizationStatus == kCLAuthorizationStatusNotDetermined)
        [manager requestWhenInUseAuthorization];
}

static NSDictionary *networkState(NSString *key)
{
    CFPropertyListRef value = SCDynamicStoreCopyValue(nullptr, (CFStringRef)key);
    return [(NSDictionary *)value autorelease];
}

static Transport macTransport(NSString *kind)
{
    if ([kind isEqualToString:(NSString *)kSCNetworkInterfaceTypeIEEE80211]) return Transport::Wifi;
    if ([kind isEqualToString:(NSString *)kSCNetworkInterfaceTypeEthernet]) return Transport::Ethernet;
    if ([kind isEqualToString:(NSString *)kSCNetworkInterfaceTypeWWAN]) return Transport::Mobile;
    return Transport::Unknown;
}

NetworkLink currentNetwork(bool readName)
{
    @autoreleasepool {
        // The global primary interface can be utun. Walk the physical services
        // in network preference order, with an active router on that service.
        NSArray *order = networkState(@"Setup:/Network/Global/IPv4")[@"ServiceOrder"];
        if (!order) return {};
        for (NSString *family in @[@"IPv4", @"IPv6"]) {
            for (NSString *service in order) {
                NSString *path = [NSString stringWithFormat:@"State:/Network/Service/%@/%@", service, family];
                NSDictionary *state = networkState(path);
                NSString *name = state[@"InterfaceName"];
                if (!name || !state[@"Router"]) continue;
                NSString *setup = [NSString stringWithFormat:@"Setup:/Network/Service/%@/Interface", service];
                Transport type = macTransport(networkState(setup)[@"Type"]);
                if (type == Transport::Unknown) continue;
                QString ssid;
                if (type == Transport::Wifi && readName) {
                    CWInterface *wifi = [[CWWiFiClient sharedWiFiClient] interfaceWithName:name];
                    NSData *bytes = [wifi ssidData];
                    if (bytes) ssid = wifiNameFromBytes(QByteArray::fromNSData(bytes));
                }
                return {type, QString::fromNSString(name) + QLatin1Char('/')
                              + QString::fromNSString(state[@"Router"]), ssid};
            }
        }
        return {Transport::Offline, {}, {}};
    }
}

} // namespace freetunnel
