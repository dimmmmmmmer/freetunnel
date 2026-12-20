package org.freetunnel.android

import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Test

class DomainRouteTest {
    private val via = DomainRoute.ListRules("Via", false, listOf("*.example.org"))
    private val direct = DomainRoute.ListRules("Direct", true, listOf("api.example.org"))
    private fun preview(host: String, manual: List<String> = emptyList()) =
        DomainRoute.check(host, true, false, manual, false, listOf(direct, via))

    @Test fun orderAndAliases() {
        assertEquals("Via", preview("API.EXAMPLE.org.").detail)
        assertEquals(false, preview("api.example.org", listOf("*.example.org")).vpn)
        assertEquals(DomainRoute.Reason.DEFAULT, preview("example.org").reason)
        assertEquals("example.org", preview("www.example.org", listOf("example.org")).detail)
        assertEquals(false, preview("пример.рф", listOf("xn--e1afmkfd.xn--p1ai")).vpn)
        for (invalid in listOf("192.0.2.1", "::1", "*.example.org", "https://example.org", "example.org.."))
            assertNull(preview(invalid).vpn)
    }

    @Test fun throughFallbackOnlyIfNoUsableRules() {
        fun route(apps: Boolean) = DomainRoute.check("example.net", true, true, emptyList(), apps, listOf(direct))
        assertEquals(DomainRoute.Reason.FALLBACK, route(false).reason)
        assertEquals(false, route(true).vpn)
        assertEquals(false, DomainRoute.check("api.example.org", true, true, emptyList(), false, listOf(direct)).vpn)
    }
}
