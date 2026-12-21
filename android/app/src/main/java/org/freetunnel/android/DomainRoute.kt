package org.freetunnel.android

/** A local preview of one split profile, independent of the connected server. */
object DomainRoute {
    data class ListRules(val name: String, val bypass: Boolean, val entries: List<String>)
    enum class Reason { INVALID, OFF, LIMIT, MANUAL, GEO, FALLBACK, DEFAULT }
    data class Result(val vpn: Boolean?, val reason: Reason, val detail: String = "")

    // Match DomainFilter's www alias without treating a bare host as a suffix.
    private fun domainKeys(input: String): Set<String> {
        val raw = input.trim()
        if (raw.endsWith("..") || raw.any { it in "*/:" }) return emptySet()
        val host = SplitRules.core(raw) ?: return emptySet()
        if (host.startsWith('*') || SplitRules.subnet(host) != null) return emptySet()
        val plain = host.removePrefix("www.")
        return buildSet {
            add(plain)
            add("www.$plain")
            if (plain != host) add("*.$plain")
            plain.forEachIndexed { index, c -> if (c == '.') add("*" + plain.substring(index)) }
        }
    }

    // Cached geo ranges already use GeoLists.subnet. Build at most 128 possible
    // prefixes once, so a large list needs no address parsing during lookup.
    private fun addressKeys(bytes: ByteArray) = buildSet {
        for (prefix in 1..bytes.size * 8) add(GeoLists.subnet(bytes, prefix.toLong()))
    }

    private fun geoMatch(lists: List<ListRules>, keys: Set<String>, address: Boolean): Result? {
        for (list in lists.sortedBy { it.bypass }) {
            val entry = list.entries.firstOrNull(keys::contains) ?: continue
            val detail = if (address) list.name + "\n" + entry else list.name
            return Result(!list.bypass, Reason.GEO, detail)
        }
        return null
    }

    fun tooLarge(size: Long) = size > 8 * 1024 * 1024

    @JvmStatic fun check(input: String, enabled: Boolean, through: Boolean, domains: List<String>,
                         hasApps: Boolean, lists: List<ListRules>): Result {
        val raw = input.trim()
        if ('/' in raw || '%' in raw) return Result(null, Reason.INVALID)
        val address = GeoLists.address(raw)
        val keys = if (address != null) addressKeys(address) else domainKeys(raw)
        if (keys.isEmpty()) return Result(null, Reason.INVALID)
        if (!enabled) return Result(true, Reason.OFF)
        if (tooLarge(lists.sumOf { list -> list.entries.sumOf { it.length.toLong() + 6 } }))
            return Result(true, Reason.LIMIT)
        val manual = domains.mapNotNull { rule -> SplitRules.core(rule)?.let { rule to it } }
        for ((rule, core) in manual) {
            val candidate = if (address != null) GeoLists.subnet(core) else core
            if (candidate in keys) return Result(through, Reason.MANUAL, rule)
        }
        geoMatch(lists, keys, address != null)?.let { return it }
        if (through && !hasApps && manual.isEmpty() && lists.none { !it.bypass && it.entries.isNotEmpty() })
            return Result(true, Reason.FALLBACK)
        return Result(!through, Reason.DEFAULT)
    }
}
