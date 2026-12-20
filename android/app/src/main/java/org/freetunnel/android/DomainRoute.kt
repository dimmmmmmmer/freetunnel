package org.freetunnel.android

/** A local preview of one split profile, independent of the connected server. */
object DomainRoute {
    data class ListRules(val name: String, val bypass: Boolean, val entries: List<String>)
    enum class Reason { INVALID, OFF, LIMIT, MANUAL, GEO, FALLBACK, DEFAULT }
    data class Result(val vpn: Boolean?, val reason: Reason, val detail: String = "")

    // Match DomainFilter's www alias without treating a bare host as a suffix.
    private fun keys(input: String): Set<String> {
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

    fun tooLarge(size: Long) = size > 8 * 1024 * 1024

    @JvmStatic fun check(input: String, enabled: Boolean, through: Boolean, domains: List<String>,
                         hasApps: Boolean, lists: List<ListRules>): Result {
        val keys = keys(input)
        if (keys.isEmpty()) return Result(null, Reason.INVALID)
        if (!enabled) return Result(true, Reason.OFF)
        if (tooLarge(lists.sumOf { list -> list.entries.sumOf { it.length.toLong() + 6 } }))
            return Result(true, Reason.LIMIT)
        val manual = domains.mapNotNull { rule -> SplitRules.core(rule)?.let { rule to it } }
        manual.firstOrNull { it.second in keys }?.let { return Result(through, Reason.MANUAL, it.first) }
        lists.sortedBy { it.bypass }.firstOrNull { it.entries.any(keys::contains) }?.let {
            return Result(!it.bypass, Reason.GEO, it.name)
        }
        if (through && !hasApps && manual.isEmpty() && lists.none { !it.bypass && it.entries.isNotEmpty() })
            return Result(true, Reason.FALLBACK)
        return Result(!through, Reason.DEFAULT)
    }
}
