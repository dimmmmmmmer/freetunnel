package org.freetunnel.android

import android.net.ConnectivityManager
import android.net.Network
import android.net.NetworkCapabilities
import android.net.VpnService
import android.os.ParcelFileDescriptor
import java.io.IOException
import java.net.DatagramSocket
import java.net.Inet6Address
import java.net.InetAddress
import java.net.InetSocketAddress

/** Route an already-protected core socket without changing the app's default network. */
internal object PhysicalIpv6 {
    fun protect(service: VpnService, manager: ConnectivityManager, socket: Int, address: ByteArray): Boolean {
        if (!service.protect(socket)) return false
        val peer = InetAddress.getByAddress(address)
        if (peer !is Inet6Address || (address[0].toInt() and 0xe0) != 0x20) return true
        // Connecting a UDP probe selects the kernel route without sending any traffic.
        if (hasRoute(peer) { service.protect(it) }) return true

        @Suppress("DEPRECATION")
        val alternatives = manager.allNetworks.mapNotNull { network ->
            val caps = manager.getNetworkCapabilities(network) ?: return@mapNotNull null
            if (!caps.hasCapability(NetworkCapabilities.NET_CAPABILITY_NOT_VPN) ||
                !caps.hasCapability(NetworkCapabilities.NET_CAPABILITY_VALIDATED) ||
                !caps.hasCapability(NetworkCapabilities.NET_CAPABILITY_NOT_RESTRICTED)) return@mapNotNull null
            network to caps.hasCapability(NetworkCapabilities.NET_CAPABILITY_NOT_METERED)
        }.sortedByDescending { it.second }

        // A network may disappear between the probe and the bind. Only the duplicate
        // descriptor is closed here; the native client still owns the socket.
        for ((network, _) in alternatives) {
            if (hasRoute(peer) { network.bindSocket(it); true } && bind(network, socket)) return true
        }
        // Keep the protected default if Android has no reachable alternative.
        return true
    }

    private fun hasRoute(peer: Inet6Address, bind: (DatagramSocket) -> Boolean): Boolean = try {
        DatagramSocket(null).use { probe ->
            if (!bind(probe)) false
            else {
                probe.connect(InetSocketAddress(peer, 443))
                true
            }
        }
    } catch (_: IOException) {
        false
    }

    private fun bind(network: Network, socket: Int): Boolean = try {
        ParcelFileDescriptor.fromFd(socket).use { network.bindSocket(it.fileDescriptor) }
        true
    } catch (_: IOException) {
        false
    }
}
