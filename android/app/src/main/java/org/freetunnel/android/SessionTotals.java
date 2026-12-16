package org.freetunnel.android;

/** Counters for one connected interval. No server identity or persistent history. */
final class SessionTotals {
    final long duration, down, up;

    SessionTotals(long duration, long down, long up) {
        this.duration = duration;
        this.down = down;
        this.up = up;
    }

    static long delta(long start, long end) {
        return start < 0 || end < start ? -1 : end - start;
    }
}
