package org.freetunnel.android

/** A change in the physical default network ends a manual choice. Repeated
 * capability updates (including VPN setup and DNS changes) do not. */
internal class NetworkPolicy {
    enum class Action { CONNECT, DISCONNECT, KEEP }
    data class Link(val id: String, val transport: Int, val wifi: String?, val portal: Boolean)
    private var applied: Pair<String, Boolean>? = null

    fun decide(link: Link?, selected: Int, trusted: Set<String>, manual: Boolean?,
               running: Boolean, alwaysOn: Boolean, blocked: Boolean): Action {
        if (link == null || selected == 0 || alwaysOn) return Action.KEEP
        val desired = when {
            manual != null -> manual
            link.portal -> return Action.KEEP
            link.transport == 0 -> return Action.KEEP
            selected and link.transport == 0 -> false
            link.transport == WIFI -> link.wifi == null || link.wifi !in trusted
            else -> true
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
    }
}
