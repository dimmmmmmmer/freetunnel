package org.freetunnel.android;

import java.io.BufferedWriter;
import java.nio.file.Files;
import java.nio.file.Paths;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;

public final class GeoBench {
    private static void measure(String name, String category, GeoLists.Kind kind, BufferedWriter out) throws Exception {
        byte[] data = Files.readAllBytes(Paths.get(name));
        GeoLists.Source source = GeoLists.parseSource("https://example.org/" + name + "#" + category);
        long[] samples = new long[7];
        for (int i = -5; i < samples.length; i++) {
            List<String> entries = new ArrayList<>();
            long start = System.nanoTime();
            GeoLists.Stats stats = GeoLists.append(data, source, kind, true, entries);
            if (i >= 0) samples[i] = System.nanoTime() - start;
            if (i == samples.length - 1) {
                Arrays.sort(samples);
                System.out.printf("%s %.3f ms, %d rules, %d skipped%n", name, samples[3] / 1e6, entries.size(), stats.skipped);
                for (String entry : entries) {
                    out.write(entry);
                    out.write('\n');
                }
            }
        }
    }

    private static void measureCachedIPs() throws Exception {
        Path directory = Files.createTempDirectory("ft-geo-bench");
        String source = "https://example.org/geoip.dat#ru";
        GeoCache cache = new GeoCache(directory);
        try {
            GeoCache.Result expected = cache.store(source, GeoLists.Kind.IPS, true, Files.readAllBytes(Paths.get("geoip.dat")));
            long[] samples = new long[7];
            for (int i = -3; i < samples.length; i++) {
                long start = System.nanoTime();
                GeoCache.Result loaded = cache.load(source, GeoLists.Kind.IPS, true);
                if (i >= 0) samples[i] = System.nanoTime() - start;
                if (!expected.entries.equals(loaded.entries)) throw new AssertionError("Cache mismatch");
            }
            Arrays.sort(samples);
            System.out.printf("Read cached IPs %.3f ms%n", samples[3] / 1e6);
        } finally {
            try (java.nio.file.DirectoryStream<Path> files = Files.newDirectoryStream(directory)) {
                for (Path file : files) Files.delete(file);
            }
            Files.delete(directory);
        }
    }

    public static void main(String[] args) throws Exception {
        try (BufferedWriter out = Files.newBufferedWriter(Paths.get(args[0]))) {
            measure("dlc.dat", "category-ru", GeoLists.Kind.SITES, out);
            measure("geoip.dat", "ru", GeoLists.Kind.IPS, out);
            measureCachedIPs();
        }
    }
}
