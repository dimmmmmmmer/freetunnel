package org.freetunnel.android

/**
 * turns the changes of several geo lists into one rebuild of the VPN. It comes when the downloads are over,
 * or [LIMIT_MS] after the first change if one of them hangs; what arrives later makes another. Until then the VPN runs on
 * the rules it was started with. Main thread only.
 */
internal class GeoRebuildGate(
    private val schedule: (Long, Runnable) -> Unit,
    private val unschedule: (Runnable) -> Unit,
    private val rebuild: (Set<String>) -> Unit,
) {
    private val changed = LinkedHashSet<String>()
    private val limit = Runnable { release() }

    fun changed(identity: String) {
        if (changed.isEmpty()) schedule(LIMIT_MS, limit)
        changed.add(identity)
    }

    /** No download is running or waiting. */
    fun idle() = release()

    fun cancel() {
        unschedule(limit)
        changed.clear()
    }

    private fun release() {
        if (changed.isEmpty()) return
        val lists = changed.toSet()
        cancel()
        rebuild(lists)
    }

    companion object { const val LIMIT_MS = 2_000L }
}
