package org.freetunnel.android

import org.junit.Assert.*
import org.junit.Test

class SplitRulesTest {
    @Test fun decimalOctetsRemainStrict() {
        for (i in 0..255) assertEquals("$i.2.3.4/32", SplitRules.subnet("$i.2.3.4"))
        for (value in listOf("", "01", "000", "+1", "-0", "256", "1234", "１", "١", "1a")) {
            assertNull(value, SplitRules.subnet("$value.2.3.4"))
        }
    }

    @Test fun anUpperBoundDoesNotTreatOverlapAsCoverage() {
        val almost = (0..254).map { "$it.0.0.0/8" }
        assertFalse(SplitRules.coversAddressFamily(almost))
        assertFalse(SplitRules.coversAddressFamily(almost + almost))
        assertTrue(SplitRules.coversAddressFamily(almost + "255.0.0.1/8"))
        assertTrue(SplitRules.coversAddressFamily(listOf("0.0.0.0/0")))
    }

    @Test fun countEachFamilyIndependentlyAndKeepTheLastAddress() {
        val halves = listOf("0.0.0.0/1", "::/1", "example.org")
        assertFalse(SplitRules.coversAddressFamily(halves))
        assertTrue(SplitRules.coversAddressFamily(halves + "8000::1/1"))
        assertFalse(SplitRules.coversAddressFamily(halves + "::ffff:0.0.0.0/96"))
        // Cover every IPv6 address except the all-ones value. A floating
        // point estimate would lose the last bit at this size.
        val almost = (1..128).map { prefix ->
            val start = java.math.BigInteger.ONE.shiftLeft(128)
                .subtract(java.math.BigInteger.ONE.shiftLeft(129 - prefix))
            val address = start.toString(16).padStart(32, '0').chunked(4).joinToString(":")
            "$address/$prefix"
        }
        assertFalse(SplitRules.coversAddressFamily(almost))
        assertFalse(SplitRules.coversAddressFamily(almost + "::1/128"))
        assertTrue(SplitRules.coversAddressFamily(almost + "ffff:ffff:ffff:ffff:ffff:ffff:ffff:ffff/128"))
    }
}
