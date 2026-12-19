package org.freetunnel.android

import org.freetunnel.android.NetworkPolicy.Action.*
import org.freetunnel.android.NetworkPolicy.Companion.ETHERNET
import org.freetunnel.android.NetworkPolicy.Companion.MOBILE
import org.freetunnel.android.NetworkPolicy.Companion.WIFI
import org.junit.Assert.assertEquals
import org.junit.Test

class NetworkPolicyTest {
    private val policy = NetworkPolicy()
    private val home = NetworkPolicy.Link("a", WIFI, "3:Home", false)
    private val cafe = NetworkPolicy.Link("b", WIFI, "5:Cafe", false)
    private val data = NetworkPolicy.Link("c", MOBILE, null, false)
    private val cable = NetworkPolicy.Link("d", ETHERNET, null, false)
    private fun decide(link: NetworkPolicy.Link?, running: Boolean = false, types: Int = WIFI or MOBILE,
                       manual: Boolean? = null, alwaysOn: Boolean = false, blocked: Boolean = false) =
        policy.decide(link, types, setOf("3:Home"), manual, running, alwaysOn, blocked)

    @Test fun noRulesOrNoUsableDefaultLeaveTheTunnelAlone() {
        assertEquals(KEEP, decide(data, types = 0))
        assertEquals(KEEP, decide(home, running = true, types = 0))
        assertEquals(KEEP, decide(null, running = true))
        assertEquals(KEEP, decide(data.copy(transport = 0), running = true))
    }

    @Test fun switchesControlTheDefaultNetworkIndependently() {
        assertEquals(CONNECT, decide(cafe))
        assertEquals(KEEP, decide(data, running = true))
        assertEquals(DISCONNECT, decide(cable, running = true))
        assertEquals(CONNECT, decide(cable, types = ETHERNET))
        assertEquals(DISCONNECT, decide(data, running = true, types = WIFI))
    }

    @Test fun addingCurrentWifiRequiresBothTheSavedIdAndName() {
        assertEquals(DISCONNECT, decide(home, running = true))
        assertEquals(CONNECT, decide(home.copy(wifi = null)))
        assertEquals(KEEP, decide(home.copy(wifi = "6:Home"), running = true))
        assertEquals(KEEP, decide(home.copy(wifi = "3:Other"), running = true))
        assertEquals(DISCONNECT, decide(home, running = true))
    }

    @Test fun aTypedNameOnlyMatchesTheExactSsidEvenOnAnotherNetworkId() {
        val trusted = setOf("3:Home", requireNotNull(NetworkPolicy.nameRule("Studio: 5G")))
        fun checkWifi(key: String?, running: Boolean) = policy.decide(
            cafe.copy(wifi = key), WIFI, trusted, null, running, false, false)
        assertEquals(DISCONNECT, checkWifi("5:Studio: 5G", true))
        assertEquals(CONNECT, checkWifi("5:studio: 5G", false))
        assertEquals(DISCONNECT, checkWifi("22:Studio: 5G", true))
        assertEquals(CONNECT, checkWifi(null, false))
        assertEquals(false, NetworkPolicy.isTrusted("22:Studio: 5G ", trusted))
        assertEquals(false, NetworkPolicy.isTrusted("22:Home", trusted))
        assertEquals("Studio: 5G", NetworkPolicy.wifiName("ssid:Studio: 5G"))
    }

    @Test fun rejectUnusableOrOverlongNamesWithoutTruncatingUtf8() {
        for (invalid in listOf("", "   ", "<unknown ssid>", "abc\ndef", "я".repeat(17))) {
            assertEquals(null, NetworkPolicy.nameRule(invalid))
        }
        val name = "я".repeat(16)
        assertEquals("ssid:$name", NetworkPolicy.nameRule(name))
    }

    @Test fun manualOverridesAndRepeatedCallbacksDoNotFightTheUser() {
        assertEquals(KEEP, decide(data, manual = false))
        assertEquals(KEEP, decide(data, manual = false))
        assertEquals(CONNECT, decide(cafe))
        assertEquals(KEEP, decide(cafe))
        assertEquals(KEEP, decide(home, running = true, manual = true))
        assertEquals(DISCONNECT, decide(cable, running = true))
    }

    @Test fun portalDefersAutomaticConnectionAndPreservesAnExistingTunnel() {
        assertEquals(KEEP, decide(cafe.copy(portal = true)))
        assertEquals(CONNECT, decide(cafe))
        assertEquals(KEEP, decide(home.copy(portal = true), running = true))
        assertEquals(DISCONNECT, decide(home, running = true))
    }

    @Test fun onlyOrExceptUseOppositeDefaultsAndKeepManualChanges() {
        val names = setOf("ssid:Home")
        fun check(link: NetworkPolicy.Link, through: Boolean, running: Boolean, manual: Boolean? = null) =
            NetworkPolicy().decide(link, NetworkPolicy.mask(through, MOBILE), names,
                manual, running, false, false, through)
        assertEquals(CONNECT, check(home, true, false))
        assertEquals(DISCONNECT, check(home, false, true))
        assertEquals(DISCONNECT, check(cafe, true, true))
        assertEquals(CONNECT, check(cafe, false, false))
        assertEquals(DISCONNECT, check(data, false, true))
        assertEquals(CONNECT, check(data, true, false))
        assertEquals(CONNECT, check(cable, false, false))
        assertEquals(DISCONNECT, check(cable, true, true))
        assertEquals(KEEP, check(data, true, false, false))
        assertEquals(KEEP, check(home.copy(wifi = null), true, false))
        assertEquals(CONNECT, check(home.copy(wifi = null), false, false))
    }

    @Test fun onlyExplicitPatternsMatchWholeWifiNames() {
        val rules = setOf("3:Home*", "ssid:Cafe?", requireNotNull(NetworkPolicy.typedRule("A.[?]**")))
        for (name in listOf("A.[я]", "A.[🚲]x", "Cafe?")) {
            assertEquals(true, NetworkPolicy.isTrusted("5:$name", rules))
        }
        for (name in listOf("Home1", "Cafe3", "a.[x]", "A.[]", "Ax[y]", "XA.[y]")) {
            assertEquals(false, NetworkPolicy.isTrusted("5:$name", rules))
        }
        assertEquals(false, NetworkPolicy.isTrusted(null, setOf("pattern:*")))
        assertEquals(false, NetworkPolicy.isTrusted("5:<unknown ssid>", setOf("pattern:*")))
    }

    @Test fun delayOnlyAutomaticWifiStopsAndRecheckTheNetwork() {
        fun sample(time: Long, link: NetworkPolicy.Link? = home, manual: Boolean? = null,
                   delay: Int = 10, blocked: Boolean = false) =
            policy.decide(link, NetworkPolicy.mask(false, MOBILE), setOf("pattern:H*"),
                manual, true, false, blocked, delaySeconds = delay, now = time)
        assertEquals(KEEP, sample(100))
        assertEquals(10100L, policy.deadline)
        assertEquals(KEEP, sample(1010))
        assertEquals(10100L, policy.deadline)
        assertEquals(KEEP, sample(2000, cafe))
        assertEquals(0L, policy.deadline)
        assertEquals(KEEP, sample(10100))
        assertEquals(KEEP, sample(20100, blocked = true))
        assertEquals(0L, policy.deadline)
        assertEquals(KEEP, sample(21000))
        assertEquals(KEEP, sample(31000, manual = true))
        assertEquals(NetworkPolicy.Reason.NONE, policy.reason)
        assertEquals(KEEP, sample(32000))
        assertEquals(DISCONNECT, sample(42000))
        assertEquals(NetworkPolicy.Reason.BYPASS, policy.reason)
        assertEquals(KEEP, sample(43000))
        assertEquals(DISCONNECT, sample(44000, data))
        assertEquals(DISCONNECT, sample(45000, delay = 0))
    }

    @Test fun throughDelaysOnlyMatchingWifiConnections() {
        fun sample(time: Long, link: NetworkPolicy.Link? = home, on: Boolean = false, manual: Boolean? = null,
                   delay: Int = 5, alwaysOn: Boolean = false) =
            policy.decide(link, NetworkPolicy.mask(true, MOBILE), setOf("ssid:Home"), manual,
                on, alwaysOn, false, through = true, delaySeconds = delay, now = time)
        assertEquals(KEEP, sample(100))
        assertEquals(NetworkPolicy.Reason.DELAY, policy.reason)
        assertEquals(KEEP, sample(5099))
        assertEquals(5100L, policy.deadline)
        assertEquals(CONNECT, sample(5100))
        assertEquals(NetworkPolicy.Reason.NONE, policy.reason)
        assertEquals(DISCONNECT, sample(5300, cafe, true))
        assertEquals(KEEP, sample(5400))
        assertEquals(CONNECT, sample(5500, data))
        assertEquals(0L, policy.deadline)
        assertEquals(KEEP, sample(5600))
        assertEquals(KEEP, sample(5700, null))
        assertEquals(0L, policy.deadline)
        assertEquals(KEEP, sample(5800))
        assertEquals(KEEP, sample(5900, alwaysOn = true))
        assertEquals(0L, policy.deadline)
        assertEquals(KEEP, sample(6000))
        assertEquals(KEEP, sample(6100, manual = false))
        assertEquals(0L, policy.deadline)
        assertEquals(CONNECT, sample(6200, manual = true))
        assertEquals(CONNECT, sample(6300, home.copy(id = "fresh"), delay = 0))
    }

    @Test fun changingModeCancelsAnOppositePendingDecision() {
        assertEquals(KEEP, policy.decide(home, NetworkPolicy.mask(false, WIFI), emptySet(),
            null, true, false, false, delaySeconds = 10, now = 100))
        assertEquals(KEEP, policy.decide(home, NetworkPolicy.mask(true, WIFI), emptySet(),
            null, false, false, false, through = true, delaySeconds = 10, now = 200))
        assertEquals(10200L, policy.deadline)
    }

    @Test fun manualChoiceRecognizesOnlyTheSameWifiAfterReconnectOrReboot() {
        val known = ManualNetwork("boot1:1", "saved-home")
        assertEquals(true, known.matches(ManualNetwork("boot1:2", "saved-home")))
        assertEquals(true, known.matches(ManualNetwork("boot2:7", "saved-home")))
        assertEquals(true, known.matches(ManualNetwork("boot1:1", null)))
        assertEquals(false, known.matches(ManualNetwork("boot1:1", "saved-cafe")))
        assertEquals(false, known.matches(ManualNetwork("boot2:1", null)))
        assertEquals(false, ManualNetwork("boot1:1", null).matches(ManualNetwork("boot1:2", null)))
    }

    @Test fun explainOnlyCurrentDecisions() {
        decide(null)
        assertEquals(NetworkPolicy.Reason.WAITING, policy.reason)
        decide(cafe.copy(portal = true))
        assertEquals(NetworkPolicy.Reason.PORTAL, policy.reason)
        decide(home, manual = false)
        assertEquals(NetworkPolicy.Reason.MANUAL, policy.reason)
        decide(cafe)
        assertEquals(NetworkPolicy.Reason.NONE, policy.reason)
        policy.decide(cafe, NetworkPolicy.ACTIVE, setOf("pattern:H*"), null, false, false, false, true)
        assertEquals(NetworkPolicy.Reason.NOT_SELECTED, policy.reason)
    }

    @Test fun neverDropSystemOrKillSwitchProtection() {
        assertEquals(KEEP, decide(home, running = true, alwaysOn = true))
        assertEquals(KEEP, decide(home, running = true, blocked = true))
        assertEquals(DISCONNECT, decide(home, running = true))
    }
}
