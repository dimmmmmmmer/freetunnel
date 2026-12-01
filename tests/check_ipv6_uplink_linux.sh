#!/usr/bin/env bash
# Run as root inside a fresh network namespace, with no external interfaces.
set -euo pipefail
binary=${1:?pass the test_netbind executable}
[[ $(id -u) == 0 && $(ls /sys/class/net) == lo ]]
ip link add primary type veth peer name p1
ip link add secondary type veth peer name p2
for dev in primary p1 secondary p2; do ip link set "$dev" up; done
ip addr add 192.0.2.1/24 dev primary
ip -6 addr add 2001:db8:1::1/64 dev secondary nodad
export FT_TEST_IPV6_PEER=2001:db8:abcd::1 FT_TEST_IPV6_PRIMARY=primary
ip -6 route add "$FT_TEST_IPV6_PEER/128" dev secondary
FT_TEST_IPV6_EXPECTED=secondary "$binary" selectsTheReachableIpv6Uplink
ip -6 addr add 2001:db8:2::1/64 dev primary nodad
ip -6 route add "$FT_TEST_IPV6_PEER/128" dev primary metric 10
FT_TEST_IPV6_EXPECTED=primary "$binary" selectsTheReachableIpv6Uplink
ip -6 route flush to "$FT_TEST_IPV6_PEER/128"
FT_TEST_IPV6_EXPECTED=primary "$binary" selectsTheReachableIpv6Uplink
