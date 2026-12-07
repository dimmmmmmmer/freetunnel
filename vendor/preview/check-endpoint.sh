#!/usr/bin/env bash
# Exercise the official RC in a temporary directory on the Linux CI runner.
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
temporary="$(mktemp -d)"
trap 'rm -rf -- "$temporary"' EXIT
cd "$temporary"
mkdir bin
server=trusttunnel-v1.3.2-rc.1-linux-x86_64.tar.gz
gh release download v1.3.2-rc.1 -R TrustTunnel/TrustTunnel -p "$server"
echo "ae325ef0701ee936f478aaea281976394f965438d155edb5a1de6d208211f54d  $server" | sha256sum -c
tar -xzf "$server" -C bin --strip-components=1
options=()
if [[ $# == 0 ]]; then
    client=trusttunnel_client-v1.3.0-linux-x86_64.tar.gz
    gh release download v1.3.0 -R TrustTunnel/TrustTunnelClient -p "$client"
    echo "99e764bb2c080f7a60c441b51ad75fa7ec00e6c8a80afe36030af37201ba32f7  $client" | sha256sum -c
    tar -xzf "$client" -C bin --strip-components=1
else
    [[ $# == 1 && "$1" == /* && -x "$1" ]]
    ln -s "$1" bin/trusttunnel_client
    options=(--client-version "0.0.0-preview.$(cut -c1-12 "$root/vendor/preview/client-ref.txt")" --parallel-transfers)
fi
fixture=$(ip -4 -o addr show scope global | awk 'NR == 1 {split($4, a, "/"); print a[1]}')
bash "$root/scripts/check-core-auth-key.sh" --bin-dir bin --fixture-ip "$fixture" --endpoint-version 1.3.2-rc.1 "${options[@]}"
