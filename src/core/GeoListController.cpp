// cppcheck-suppress-file missingIncludeSystem
#include "core/GeoListController.h"
#include <QThread>
#include <memory>
#include <utility>
namespace freetunnel {
bool GeoListController::updateDue(const QDateTime &updated, const QDateTime &now, int hours)
{
    return !updated.isValid() || (hours > 0 && updated.secsTo(now) >= qint64(hours) * 3600);
}
QString GeoListController::key(const GeoListDefinition &definition)
{
    return definition.source + QChar(0) + QString::number(int(definition.kind))
            + QLatin1Char(':') + QString::number(int(definition.direction));
}
GeoListController::GeoListController(QString directory, QObject *parent)
    : QObject(parent), m_directory(std::move(directory)), m_updater(m_directory)
{
    m_timer.setInterval(5 * 60 * 1000);
    connect(&m_timer, &QTimer::timeout, this, &GeoListController::schedule);
    m_timer.start();
    connect(&m_updater, &GeoListUpdater::finished, this,
            [this](const GeoListDefinition &definition, const CachedGeoList &list, const QString &error) {
        const QString identity = key(definition);
        auto &state = m_states[identity];
        state.busy = false;
        state.error = error;
        if (error.isEmpty()) {
            if (state.list.entries != list.entries) {
                state.list = list;
                emit rulesChanged(identity);
            } else {
                state.list.stats = list.stats;
                state.list.updated = list.updated;
            }
        }
        emit changed();
        pump();
    });
}
const GeoListState &GeoListController::state(const GeoListDefinition &definition) const
{
    static const GeoListState empty;
    const auto found = m_states.constFind(key(definition));
    return found == m_states.cend() ? empty : found.value();
}
void GeoListController::setDefinitions(const QList<GeoListDefinition> &definitions, int updateHours)
{
    m_definitions.clear();
    for (const auto &definition : definitions) {
        const QString identity = key(definition);
        const bool enabledElsewhere = m_definitions.value(identity).enabled;
        m_definitions[identity] = definition;
        m_definitions[identity].enabled |= enabledElsewhere;
    }
    m_updateHours = updateHours;
    schedule();
}
void GeoListController::refresh(const GeoListDefinition &definition)
{
    if (m_definitions.contains(key(definition))) enqueue(key(definition), true);
}
void GeoListController::schedule()
{
    for (auto it = m_definitions.cbegin(); it != m_definitions.cend(); ++it)
        if (it->enabled) enqueue(it.key(), false);
}
void GeoListController::enqueue(const QString &identity, bool force)
{
    if (force) m_forced.insert(identity);
    if (!m_queue.contains(identity)) m_queue.append(identity);
    pump();
}
void GeoListController::pump()
{
    if (m_loading || m_updater.busy()) return;
    while (!m_queue.isEmpty()) {
        const QString identity = m_queue.takeFirst();
        if (!m_definitions.contains(identity)) { m_forced.remove(identity); continue; }
        const auto definition = m_definitions.value(identity);
        auto &state = m_states[identity];
        if (!state.loaded) {
            m_loading = true;
            state.busy = true;
            auto result = std::make_shared<CachedGeoList>();
            QThread *worker = QThread::create([directory = m_directory, definition, result] {
                QString ignored;
                GeoListCache(directory).load(definition.source, definition.kind,
                                             definition.direction, result.get(), &ignored);
            });
            // Qt joins a QThread::create worker when it is deleted (Qt 6.3+).
            // Own it so shutdown cannot leave a parser running past this object.
            worker->setParent(this);
            connect(worker, &QThread::finished, this, [this, identity, result] {
                auto &loaded = m_states[identity];
                loaded.list = std::move(*result);
                loaded.loaded = true;
                loaded.busy = false;
                m_loading = false;
                m_queue.prepend(identity);
                if (!loaded.list.entries.empty()) emit rulesChanged(identity);
                emit changed();
                pump();
            });
            connect(worker, &QThread::finished, worker, &QObject::deleteLater);
            worker->start();
            emit changed();
            return;
        }
        const bool forced = m_forced.remove(identity);
        const auto now = QDateTime::currentDateTimeUtc();
        const bool due = updateDue(state.list.updated, now, m_updateHours);
        const bool retry = !state.attempted.isValid() || state.attempted.secsTo(now) >= 3600;
        if (!forced && (!definition.enabled || !due || !retry
                        || (m_updateHours == 0 && !state.list.entries.empty()))) continue;
        state.busy = true;
        state.attempted = now;
        m_updater.start(definition);
        emit changed();
        return;
    }
}
}
