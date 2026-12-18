package org.freetunnel.android

/** A change in the physical default network ends a manual choice. Repeated
 * capability updates (including VPN setup and DNS changes) do not. */
internal class NetworkPolicy {
    enum class Action { CONNECT, DISCONNECT, KEEP }
    data class Link(val id: String, val transport: Int, val wifi: String?, val portal: Boolean)
    private var applied: Pair<String, Boolean>? = null

    fun decide(link: Link?, selected: Int, trusted: Set<String>, manual: Boolean?,
               running: Boolean, alwaysOn: Boolean, blocked: Boolean, through: Boolean = false): Action {
        if (link == null || selected == 0 || alwaysOn) return Action.KEEP
        val desired = when {
            manual != null -> manual
            link.portal -> return Action.KEEP
            link.transport == 0 -> return Action.KEEP
            link.transport == WIFI && isTrusted(link.wifi, trusted) -> through
            else -> selected and link.transport != 0
        }
        // Never tear down a retained kill-switch TUN in response to a network callback.
        if (blocked && !desired) return Action.KEEP
        val next = link.id to desired
        if (applied == next) return Action.KEEP
        applied = next
        return when {
            desired == running -> Action.KEEP
            desired -> Action.CONNECT
            else -> Action.DISCONNECT
        }
    }

    companion object {
        const val WIFI = 1
        const val MOBILE = 2
        const val ETHERNET = 4
        const val ALL = WIFI or MOBILE or ETHERNET
        // Zero already means monitoring is off, including on revocation.
        const val ACTIVE = 8

        @JvmStatic fun mask(through: Boolean, selected: Int): Int =
            ACTIVE or (if (through) selected else ALL xor selected)

        // Current Wi-Fi keeps Android's numeric ID. Only a name typed by
        // the user can match other networks broadcasting the same SSID.
        @JvmStatic fun wifiName(key: String) = key.substringAfter(':')

        @JvmStatic fun nameRule(name: String): String? {
            if (name.isBlank() || name == "<unknown ssid>" || name.any { it.isISOControl() } ||
                name.toByteArray(Charsets.UTF_8).size > 32) return null
            return "ssid:$name"
        }

        @JvmStatic fun isTrusted(current: String?, trusted: Set<String>): Boolean {
            if (current == null) return false
            if (current in trusted) return true
            val rule = nameRule(wifiName(current)) ?: return false
            return rule in trusted
        }
    }
}
