package org.freetunnel.android

import android.net.ConnectivityManager
import java.net.InetAddress
import java.security.SecureRandom

internal object PrivateTunnelAddress {
    private val random = SecureRandom()
    data class Prefix(val address: InetAddress, val prefixLength: Int)

    @Suppress("DEPRECATION")
    fun activePrefixes(manager: ConnectivityManager): List<Prefix> =
        manager.allNetworks.flatMap { network ->
            manager.getLinkProperties(network)?.linkAddresses.orEmpty().map { Prefix(it.address, it.prefixLength) }
        }

    fun pick(ipv6: Boolean, used: List<Prefix>): InetAddress {
        repeat(96) { attempt ->
            val bytes = ByteArray(if (ipv6) 16 else 4)
            random.nextBytes(bytes)
            if (ipv6) {
                bytes[0] = 0xfd.toByte()
            } else {
                when (attempt / 32) {
                    0 -> { bytes[0] = 10; bytes[1] = (16 + random.nextInt(239)).toByte() }
                    1 -> { bytes[0] = 172.toByte(); bytes[1] = (16 + random.nextInt(16)).toByte() }
                    else -> { bytes[0] = 192.toByte(); bytes[1] = 168.toByte() }
                }
                bytes[3] = (2 + random.nextInt(252)).toByte()
            }
            val address = InetAddress.getByAddress(bytes)
            if (used.none { overlaps(bytes, it) }) return address
        }
        throw IllegalStateException("No free private address for the VPN interface")
    }
    private fun overlaps(address: ByteArray, link: Prefix): Boolean {
        val other = link.address.address
        if (other.size != address.size) return false
        val wholeBytes = link.prefixLength / 8
        for (index in 0 until wholeBytes) {
            if (address[index] != other[index]) return false
        }
        val remaining = link.prefixLength % 8
        if (remaining == 0) return true
        val mask = 0xff and (0xff shl (8 - remaining))
        return ((address[wholeBytes].toInt() xor other[wholeBytes].toInt()) and mask) == 0
    }

}
