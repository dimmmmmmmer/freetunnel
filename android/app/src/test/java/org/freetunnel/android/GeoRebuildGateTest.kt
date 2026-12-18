package org.freetunnel.android

import org.junit.Assert.assertEquals
import org.junit.Test

class GeoRebuildGateTest {
    private var now = 0L
    private var timer: Pair<Long, Runnable>? = null
    private val rebuilds = ArrayList<Pair<Long, Set<String>>>()
    private val gate = GeoRebuildGate({ delay, action -> timer = now + delay to action }, { timer = null },
        { rebuilds.add(now to it) })

    private fun at(time: Long) {
        timer?.let { (due, action) -> if (due <= time) { now = due; timer = null; action.run() } }
        now = time
    }

    @Test fun twoListsCloseTogetherMakeOneRebuild() {
        gate.changed("sites")
        at(500)
        gate.changed("ips")
        gate.idle()
        at(200_000)
        assertEquals(listOf(500L to setOf("sites", "ips")), rebuilds)
    }

    @Test fun aListThatHangsHoldsTheOthersForTwoSecondsAtMost() {
        gate.changed("sites")
        at(1_999)
        assertEquals(emptyList<Any>(), rebuilds)
        at(2_000)
        assertEquals(listOf(2_000L to setOf("sites")), rebuilds)
    }

    @Test fun theLimitCountsFromTheFirstChange() {
        gate.changed("a")
        at(1_000)
        gate.changed("b")
        at(2_000)
        assertEquals(listOf(2_000L to setOf("a", "b")), rebuilds)
    }

    @Test fun aListThatComesAfterTheLimitIsAppliedToo() {
        gate.changed("sites")
        at(2_000)
        at(70_000)
        gate.changed("ips")
        gate.idle()
        assertEquals(listOf(2_000L to setOf("sites"), 70_000L to setOf("ips")), rebuilds)
    }

    @Test fun downloadsThatChangeNothingRebuildNothing() {
        gate.idle()
        at(200_000)
        assertEquals(emptyList<Any>(), rebuilds)
    }

    @Test fun nothingIsRebuiltAfterTheServiceIsGone() {
        gate.changed("sites")
        gate.cancel()
        gate.idle()
        at(200_000)
        assertEquals(emptyList<Any>(), rebuilds)
    }
}
