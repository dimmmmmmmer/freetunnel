#!/usr/bin/env bash
# Inner helper for run-ctest.sh — gnome-keyring in a dbus-run-session.
set -euo pipefail
BUILD_DIR="${1:?build dir required}"
shift
eval "$(echo "" | gnome-keyring-daemon --unlock --components=secrets 2>/dev/null || true)"
eval "$(gnome-keyring-daemon --start --components=secrets 2>/dev/null || true)"
# Qt Test writes to per-suite files, leaving ctest's stdout empty. Surface
# the failing assertion and its location even in jobs without report artifacts.
if ctest --test-dir "$BUILD_DIR" -j1 --output-on-failure "$@"; then
  exit 0
else
  status=$?
fi
for report in "$BUILD_DIR"/report-*.txt; do
  [[ -f "$report" ]] || continue
  grep -H -A4 -E '^(FAIL!|QFATAL)' "$report" || true
done
exit "$status"
