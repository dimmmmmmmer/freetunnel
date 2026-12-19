# FreeTunnel performance checks

These local benchmarks use the same two public databases that a fresh install
downloads. They exercise the production parsers, startup log restoration, Android
cache and Swift tunnel configuration. They do not connect to a server. Measure
network throughput, first connection and frame times separately on each target.

## Sample run

Compared with `1687b69d` on macOS, with Qt 6.8.2 and Java 8 x86_64 under Rosetta
and Swift 6.3.3 arm64. Values are milliseconds. Compare each row to its own
baseline. Timing varies by machine, database version and runtime.

| Operation | Baseline | Updated |
| --- | ---: | ---: |
| Desktop, parse Russian sites | 1.77 | 1.52 |
| Desktop, parse Russian IP addresses | 60.04 | 27.94 |
| Desktop, start backend and restore 200 lines from a 100,200-line log | 16 | 2 |
| Android, parse Russian sites | 5.79 | 1.35 |
| Android, parse Russian IP addresses | 16.32 | 10.36 |
| Android, read and parse cached IP file | 42.80 | 16.04 |
| Android, check for full address family bypass | 49.89 | 15.79 |
| iOS core, parse Russian sites | 17.77 | 5.72 |
| iOS core, parse Russian IP addresses | 107.13 | 33.54 |
| iOS core, decode cached IP snapshot | 6.87 | 6.33 |
| iOS core, build tunnel configuration | 21.81 | 15.57 |
| iOS core, read tunnel configuration | 13.20 | 12.61 |
| iOS core, format 1,000 native log entries | 23.06 | 3.00 |
| iOS core, convert 1,000 entries for display | 1.58 | 1.53 |

Each parser produced 2,131 domain rules and 25,492 IP rules. The desktop and
Android lists and the Swift tunnel configuration matched their original output
byte for byte. Peak resident memory of the benchmark processes (median of three
runs with `/usr/bin/time -l`) fell from 69 to 33 MiB for Qt, 363 to 221 MiB for
the JVM and 102 to 44 MiB for Swift. These figures include the runtime, input
buffers and test data. They are specific to these programs on this Mac.

## Reproduce

Save the [site database](https://github.com/v2fly/domain-list-community/releases/latest/download/dlc.dat)
and [IP database](https://github.com/runetfreedom/russia-blocked-geoip/releases/latest/download/geoip.dat)
in one temporary directory. Reuse those exact files for both revisions.
The sample used these SHA-256 digests.

```text
422712ea16b3ea2229601edfa58d3f00a2866960e5a9e5132477a22442be03fa  dlc.dat
70beedb81286f87a89b115dea06350f1afd1979c8d836646ddaa4fed05ea0b23  geoip.dat
```

Run the following from the source root, setting `data` to that directory
and `label` to a new name for each build. Use the same benchmark sources for
both builds. The parsers report the median of seven runs after warmup. The Kotlin
coverage check uses eleven runs after five warmups.
The sample uses the median of three fresh process runs, alternating their
order. Use `cmp` on each pair of output files before comparing timings.

```bash
data=/absolute/path/to/databases
label=updated
out="$data/$label"
mkdir -p "$out"

# Linux or another Qt 6 installation with pkg-config
c++ -O3 -std=c++20 -Iinclude src/core/GeoRules.cpp tests/performance/bench.cpp \
    $(pkg-config --cflags --libs Qt6Core Qt6Network) -o "$out/bench-qt"
(cd "$data" && "$out/bench-qt" "$out/qt.txt")

# JVM, without the Android SDK
javac -d "$out" android/app/src/main/java/org/freetunnel/android/{GeoLists,GeoCache}.java \
    tests/performance/GeoBench.java
(cd "$data" && java -Xms256m -Xmx256m -cp "$out" org.freetunnel.android.GeoBench "$out/android.txt")

# Kotlin on the JVM, using the Android output from above
kotlinc android/app/src/main/java/org/freetunnel/android/SplitRules.kt \
    tests/performance/bench-rules.kt -include-runtime -d "$out/rules.jar"
java -jar "$out/rules.jar" "$out/android.txt"

# FreeTunnelCore on macOS
swift build -c release --package-path ios/FreeTunnelCore
dir=ios/FreeTunnelCore/.build/release
swiftc -O -I "$dir/Modules" tests/performance/bench.swift \
    "$dir"/{FreeTunnelCore,TOMLDeserializer,NetTime}.build/*.o -o "$out/bench-ios"
(cd "$data" && "$out/bench-ios" "$out/tunnel.toml")
```

For Qt frameworks on macOS, replace the pkg-config flags with
`-F"$qt/lib" -I"$qt/lib/QtCore.framework/Headers" -I"$qt/lib/QtNetwork.framework/Headers" -framework QtCore -framework QtNetwork -Wl,-rpath,"$qt/lib"`
and use the architecture of the installed Qt. The sample used `-arch x86_64`.

To measure desktop startup, build the existing `test_backend_logs` target
in Release mode with the same test fixture on both revisions. Run
`QT_QPA_PLATFORM=offscreen ./test_backend_logs startupWithLargeLog` seven
times and take the median. The test verifies the restored text independently
of elapsed time. The baseline uses the original log reader in the same backend
with geo lists disabled.
