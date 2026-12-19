package org.freetunnel.android

/** A change in the physical default network ends a manual choice. Repeated
 * capability updates (including VPN setup and DNS changes) do not. */
internal class NetworkPolicy {
    enum class Action { CONNECT, DISCONNECT, KEEP }
    data class Link(val id: String, val transport: Int, val wifi: String?, val portal: Boolean)
    private var applied: Pair<String, Boolean>? = null

    enum class Reason { NONE, MANUAL, BYPASS, NOT_SELECTED, PORTAL, WAITING, WIFI_UNKNOWN, DELAY }
    var reason = Reason.NONE
        private set
    var deadline = 0L
        private set
    private data class Pending(val link: Link, val seconds: Int, val connect: Boolean)
    private var pending: Pending? = null

    private fun initialReason(link: Link?, selected: Int, alwaysOn: Boolean, manual: Boolean?) = when {
        selected == 0 || alwaysOn -> Reason.NONE
        link == null || link.transport == 0 -> Reason.WAITING
        manual == false -> Reason.MANUAL
        manual == true -> Reason.NONE
        link.portal -> Reason.PORTAL
        else -> Reason.NONE
    }

    private fun offReason(link: Link, trusted: Set<String>, through: Boolean) = when {
        link.transport == WIFI && trusted.isNotEmpty() && link.wifi == null -> Reason.WIFI_UNKNOWN
        through -> Reason.NOT_SELECTED
        else -> Reason.BYPASS
    }

    fun decide(link: Link?, selected: Int, trusted: Set<String>, manual: Boolean?,
               running: Boolean, alwaysOn: Boolean, blocked: Boolean, through: Boolean = false,
               delaySeconds: Int = 0, now: Long = 0): Action {
        val previous = pending
        val due = deadline
        pending = null
        deadline = 0
        reason = initialReason(link, selected, alwaysOn, manual)
        if (link == null || selected == 0 || alwaysOn || reason == Reason.WAITING ||
            reason == Reason.PORTAL) return Action.KEEP
        val wifi = link.transport == WIFI
        val desired = manual ?: if (wifi && isTrusted(link.wifi, trusted)) through
                                else selected and link.transport != 0
        // Never tear down a retained kill-switch TUN in response to a network callback.
        if (blocked && !desired) return Action.KEEP
        if (!desired && manual == null) reason = offReason(link, trusted, through)
        val next = link.id to desired
        if (applied == next) return Action.KEEP
        // The selected mode delays only its own action on a matching Wi-Fi.
        if (manual == null && wifi && desired == through && running != desired && !blocked && delaySeconds > 0) {
            val key = Pending(link, delaySeconds, desired)
            val until = if (key == previous) due else now + delaySeconds * 1000L
            if (now < until) {
                if (desired) reason = Reason.DELAY
                pending = key
                deadline = until
                return Action.KEEP
            }
        }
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

        val delays = listOf(0, 5, 10, 30, 60, 300)
        const val DEFAULT_DELAY = 10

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

        @JvmStatic fun typedRule(name: String): String? {
            val exact = nameRule(name) ?: return null
            return if ('*' in name || '?' in name) "pattern:$name" else exact
        }

        // Match whole Unicode characters. Only * and ? have special meaning.
        private fun matches(pattern: String, name: String): Boolean {
            val input = name.codePoints().toArray()
            val matched = BooleanArray(input.size + 1)
            matched[0] = true
            for (token in pattern.codePoints().toArray()) {
                if (token == '*'.code) {
                    for (i in input.indices) matched[i + 1] = matched[i + 1] || matched[i]
                } else {
                    for (i in input.indices.reversed()) {
                        matched[i + 1] = matched[i] && (token == '?'.code || token == input[i])
                    }
                    matched[0] = false
                }
            }
            return matched.last()
        }

        @JvmStatic fun isTrusted(current: String?, trusted: Set<String>): Boolean {
            if (current == null) return false
            val name = wifiName(current)
            val rule = nameRule(name) ?: return false
            return current in trusted || rule in trusted || trusted.any {
                it.startsWith("pattern:") && matches(wifiName(it), name)
            }
        }
    }
}

// A Wi-Fi fingerprint identifies a saved Android network, even when its live
// handle changes. Never extend a pause to a new handle by guessing its SSID.
internal data class ManualNetwork(val handle: String, val fingerprint: String?) {
    fun matches(current: ManualNetwork): Boolean {
        if (fingerprint != null && current.fingerprint != null) return fingerprint == current.fingerprint
        return handle == current.handle
    }
}
