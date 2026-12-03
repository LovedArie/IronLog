#include "vm/TodayVM.h"

#include <algorithm>
#include <set>

#include "services/QtConvert.h"

using namespace ironlog;

TodayVM::TodayVM(QObject* parent) : QObject(parent), m_c(Controller::instance()) { Q_ASSERT(m_c); }
TodayVM* TodayVM::create(QQmlEngine*, QJSEngine*) { return new TodayVM; }

QVariantList TodayVM::doneToday() const {
    const Log& log = m_c->log();
    const Date today = m_c->today();
    struct Row { int minute; QVariantMap map; };
    std::vector<Row> rows;

    for (const Session& s : log.sessions) {
        if (s.deleted || !(s.date == today)) continue;
        int sets = 0;
        std::set<std::string> exercises;
        for (const StrengthSet& x : log.sets)
            if (!x.deleted && x.sessionId == s.id) { ++sets; exercises.insert(x.exerciseId); }
        int cardioMinutes = 0;
        for (const CardioEntry& c : log.cardio)
            if (!c.deleted && c.sessionId == s.id) cardioMinutes += c.minutes;
        // A session that was started and left with nothing logged isn't "done".
        if (sets == 0 && cardioMinutes == 0 && s.minutes == 0) continue;
        QStringList meta;
        const int minutes = s.minutes > 0 ? s.minutes : cardioMinutes;
        if (minutes > 0) meta << QStringLiteral("%1 min").arg(minutes);
        if (sets > 0) meta << QStringLiteral("%1 %2").arg(sets).arg(sets == 1 ? "set" : "sets");
        rows.push_back({s.minute, {{"name", toQt(s.title)}, {"meta", meta.join(" · ")},
                                   {"kind", toQt(s.kind)}, {"sessionId", toQt(s.id)}}});
    }
    // Cardio logged by hand, without a session.
    for (const CardioEntry& c : log.cardio) {
        if (c.deleted || !(c.date == today) || !c.sessionId.empty()) continue;
        QString name = toQt(c.kind);
        if (!name.isEmpty()) name[0] = name[0].toUpper();
        rows.push_back({c.minute, {{"name", name}, {"meta", QStringLiteral("%1 min").arg(c.minutes)},
                                   {"kind", "cardio"}, {"sessionId", ""}}});
    }
    for (const MobilityEntry& m : log.mobility) {
        if (m.deleted || !(m.date == today)) continue;
        const QString name = m.routineId == "morning" ? QStringLiteral("Morning stretch")
                           : m.routineId == "addons" ? QStringLiteral("Add-on stretches")
                           : m.routineId == "cooldown" ? QStringLiteral("Cool-down stretch")
                           : QStringLiteral("Stretch");
        rows.push_back({m.minute, {{"name", name}, {"meta", QStringLiteral("%1 min").arg(m.minutes)},
                                   {"kind", "stretch"}, {"sessionId", ""}}});
    }
    std::stable_sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) { return a.minute < b.minute; });
    QVariantList out;
    for (const Row& r : rows) out << r.map;
    return out;
}
