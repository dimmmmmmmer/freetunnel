#!/usr/bin/env bash
# Run only on a fresh Actions emulator, before the normal device suite.
# The same runner signs both debug builds. No release key or real data.
set -euo pipefail
app=org.freetunnel.android
old=upgrade-from
previous="${1:?pass the previous stable Android version}"
target=$(python3 -c 'from scripts.stable_releases import source_version; print(source_version("android"))')
python3 - "$previous" "$target" "$old" <<'PYTHON'
from pathlib import Path
import sys
from scripts.stable_releases import source_version, version_key
previous, target, old = sys.argv[1:]
if previous != source_version("android", Path(old)) or version_key(previous) >= version_key(target):
    sys.exit(f"Invalid Android upgrade source: {previous} -> {target}")
print(f"Testing Android upgrade {previous} -> {target}")
PYTHON
[[ "${GITHUB_ACTIONS:-}" == true && "$(adb get-serialno)" == emulator-* ]]
installed="$(adb shell pm list packages "$app" | tr -d '\r')"
[[ -z "$installed" ]] || { echo "Upgrade test needs a fresh emulator" >&2; exit 1; }

# Build the previous stable Java/Kotlin app with the same verified native
# runtime as the new app. No tunnel is started during the storage test.
cp android/core-source.json "$old/android/"
cp -R android/app/libs "$old/android/app/"
cp -R vendor/trusttunnel/. "$old/vendor/trusttunnel/"
cp scripts/{build-trusttunnel-android,export-patched-boringssl}.sh "$old/scripts/"
cp tests/fixtures/android-upgrade/UpgradeDeviceTest.kt "$old/android/app/src/androidTest/java/org/freetunnel/android/"
./android/gradlew -p "$old/android" --no-daemon :app:installDebug :app:installDebugAndroidTest

run_case() {
    adb shell am instrument -w -e expectedVersion "$2" -e class "$app.UpgradeDeviceTest#$1" \
        "$app.test/androidx.test.runner.AndroidJUnitRunner" | tee "$RUNNER_TEMP/upgrade-$1.txt"
    grep -Eq '^OK \(1 test\)[[:space:]]*$' "$RUNNER_TEMP/upgrade-$1.txt"
}

run_case seed "$previous"
./android/gradlew -p android --no-daemon :app:assembleDebug
adb install -r android/app/build/outputs/apk/debug/app-debug.apk
run_case upgraded "$target"
adb uninstall "$app.test"
adb uninstall "$app"
