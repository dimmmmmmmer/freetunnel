// cppcheck-suppress-file missingIncludeSystem
#include "core/GeoRules.h"
#include <QElapsedTimer>
#include <QFile>
#include <QTextStream>
#include <algorithm>
#include <array>

using namespace freetunnel;

static void measure(const QString &name, const QString &category, GeoListKind kind, QTextStream &out)
{
    QFile file(name);
    if (!file.open(QIODevice::ReadOnly))
        qFatal("Missing input file");
    const auto data = file.readAll();
    const auto source = parseGeoSource("https://example.org/" + name + "#" + category);
    std::array<qint64, 7> samples{};
    std::vector<std::string> entries;
    GeoListStats stats;
    for (int i = -1; i < int(samples.size()); ++i) {
        stats = {};
        std::vector<std::string> parsed;
        QString error;
        QElapsedTimer timer;
        timer.start();
        if (!appendGeoEntries(data, source, kind, GeoDirection::Bypass, &parsed, &stats, &error))
            qFatal("%s", qPrintable(error));
        if (i >= 0)
            samples[i] = timer.nsecsElapsed();
        entries = std::move(parsed);
    }
    std::sort(samples.begin(), samples.end());
    QTextStream(stdout) << name << " " << samples[3] / 1e6 << " ms, " << entries.size()
                        << " rules, " << stats.skipped << " skipped\n";
    for (const auto &entry : entries)
        out << QString::fromStdString(entry) << '\n';
}

int main(int argc, char **argv)
{
    if (argc != 2)
        return 1;
    QFile output(QString::fromLocal8Bit(argv[1]));
    if (!output.open(QIODevice::WriteOnly))
        return 1;
    QTextStream out(&output);
    measure("dlc.dat", "category-ru", GeoListKind::Sites, out);
    measure("geoip.dat", "ru", GeoListKind::Ips, out);
}
