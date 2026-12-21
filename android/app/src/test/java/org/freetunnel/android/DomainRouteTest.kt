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
        for (invalid in listOf("192.0.2.256", "127.1", "2001:::1", "192.0.2.1:443", "192.0.2.0/24", "*.example.org", "https://example.org", "example.org.."))
            assertNull(preview(invalid).vpn)
    }

    @Test fun numericAddressesAndNonByteAlignedSubnets() {
        val geo = DomainRoute.ListRules("Ranges", false, listOf("192.0.2.0/24", "2001:db8:0:0:8000::/65"))
        fun route(ip: String, rules: List<String> = emptyList()) =
            DomainRoute.check(ip, true, false, rules, false, listOf(geo))
        assertEquals("Ranges\n192.0.2.0/24", route(" 192.0.2.128 ").detail)
        assertEquals(false, route("192.0.2.127", listOf("192.0.2.9/25")).vpn)
        assertEquals(true, route("192.0.2.128", listOf("192.0.2.9/25")).vpn)
        assertEquals(DomainRoute.Reason.MANUAL, route("192.0.2.1", listOf("192.0.2.1")).reason)
        assertEquals(false, route("2001:0DB8:0:0:0:0:0:1", listOf("2001:db8::1")).vpn)
        assertEquals(DomainRoute.Reason.GEO, route("2001:db8:0:0:ffff::1").reason)
        assertEquals(DomainRoute.Reason.DEFAULT, route("2001:db8::1").reason)
        assertEquals(DomainRoute.Reason.DEFAULT, route("::ffff:192.0.2.1").reason)
        assertEquals(false, route("2001:db8:0:0:8000::", listOf("2001:db8:0:0:8000::/65")).vpn)
        assertEquals(true, DomainRoute.check("::1", true, true, listOf("::1"), false, emptyList()).vpn)
    }

    @Test fun throughFallbackOnlyIfNoUsableRules() {
        fun route(apps: Boolean) = DomainRoute.check("example.net", true, true, emptyList(), apps, listOf(direct))
        assertEquals(DomainRoute.Reason.FALLBACK, route(false).reason)
        assertEquals(false, route(true).vpn)
        assertEquals(false, DomainRoute.check("api.example.org", true, true, emptyList(), false, listOf(direct)).vpn)
    }
}
