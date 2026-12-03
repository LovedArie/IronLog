#include "vm/LogVM.h"

#include <QSet>
#include <algorithm>

#include "core/Stats.h"
#include "vm/LogText.h"

using namespace ironlog;

namespace {

template <typename T>
void bury(T& record, qint64 now) {   // a tombstone, so the delete can be merged later (ADR-015)
    record.deleted = true;
    record.updatedAt = now;
}

// Live sets of a session, in time order.
std::vector<const StrengthSet*> setsOfSession(const Log& log, const Id& sessionId) {
    std::vector<const StrengthSet*> out;
    for (const StrengthSet& s : log.sets)
        if (!s.deleted && s.sessionId == sessionId) out.push_back(&s);
    std::stable_sort(out.begin(), out.end(), [](const StrengthSet* a, const StrengthSet* b) { return earlier(*a, *b); });
    return out;
}

// Sets of a day that belong to no live session (old or hand-made data).
std::vector<const StrengthSet*> looseSets(const Log& log, Date day) {
    std::vector<const StrengthSet*> out;
    for (const StrengthSet& s : log.sets)
        if (!s.deleted && s.date == day && (s.sessionId.empty() || !findById(log.sessions, s.sessionId))) out.push_back(&s);
    std::stable_sort(out.begin(), out.end(), [](const StrengthSet* a, const StrengthSet* b) { return earlier(*a, *b); });
    return out;
}

const CardioEntry* cardioOfSession(const Log& log, const Id& sessionId) {
    for (const CardioEntry& c : log.cardio)
        if (!c.deleted && c.sessionId == sessionId) return &c;
    return nullptr;
}

QString sessionMeta(const Log& log, const Session& s, Unit user) {
    const auto sets = setsOfSession(log, s.id);
    if (const CardioEntry* c = cardioOfSession(log, s.id); c && sets.empty()) return text::cardio(*c, user);
    QStringList parts;
    if (s.minutes > 0) parts << QStringLiteral("%1 min").arg(s.minutes);
    if (!sets.empty()) parts << QStringLiteral("%1 %2").arg(sets.size()).arg(sets.size() == 1 ? "set" : "sets");
    return parts.join(QStringLiteral(" · "));
}

QString routineTitle(const Catalog& catalog, const std::string& id) {
    if (const Routine* r = catalog.routine(id)) return toQt(r->title);
    if (id == "cooldown") return QStringLiteral("Cool-down stretch");
    return QStringLiteral("Stretch");
}

QString checkInMeta(const BodyCheckIn& c, Unit user) {
    QString out = text::weight(c.bodyweight, c.unit, user);
    if (c.waistCm > 0) out += QStringLiteral(" · %1 cm").arg(text::num(c.waistCm));
    return out;
}

QVariantMap setRow(const StrengthSet& s, const Catalog& catalog, Unit user, const QSet<QString>& prs) {
    return {{"id", toQt(s.id)}, {"exerciseId", toQt(s.exerciseId)}, {"name", toQt(catalog.exerciseName(s.exerciseId))},
            {"text", text::set(s, user)}, {"pr", prs.contains(toQt(s.id))}, {"type", toQt(s.type)}, {"note", toQt(s.note)}};
}

double weightStep(Unit user) { return user == Unit::Kg ? 2.5 : 5.0; }

} // namespace

LogVM::LogVM(QObject* parent) : QObject(parent), m_c(Controller::instance()) { Q_ASSERT(m_c); }
LogVM* LogVM::create(QQmlEngine*, QJSEngine*) { return new LogVM; }

QVariantList LogVM::days(int count) const {
    const Date today = m_c->today();
    QVariantList out;
    for (int i = count - 1; i >= 0; --i) {
        const Date d = today.addDays(-i);
        const QString iso = isoOf(d);
        out << QVariantMap{{"iso", iso}, {"weekday", QLocale::c().toString(toQDate(d), QStringLiteral("ddd"))},
                           {"day", d.day}, {"label", dayLabel(d)}, {"entries", entries(iso).size()}, {"today", i == 0}};
    }
    return out;
}

QVariantList LogVM::entries(const QString& iso) const {
    const Log& log = m_c->log();
    const Unit user = log.profile.units;
    const Date day = dateOf(iso);
    struct Row { int minute; QVariantMap map; };
    std::vector<Row> rows;
    auto add = [&](int minute, const char* type, const Id& id, const QString& title, const QString& meta) {
        rows.push_back({minute, {{"type", type}, {"id", toQt(id)}, {"title", title}, {"meta", meta}, {"time", text::clock(minute)}}});
    };

    for (const Session& s : stats::sessionsOn(log, day)) add(s.minute, "session", s.id, toQt(s.title), sessionMeta(log, s, user));
    const auto loose = looseSets(log, day);
    if (!loose.empty())
        add(loose.front()->minute, "sets", "", QStringLiteral("Strength"),
            QStringLiteral("%1 %2").arg(loose.size()).arg(loose.size() == 1 ? "set" : "sets"));
    for (const CardioEntry& c : log.cardio)
        if (!c.deleted && c.date == day && (c.sessionId.empty() || !findById(log.sessions, c.sessionId)))
            add(c.minute, "cardio", c.id, text::capitalized(toQt(c.kind)), text::cardio(c, user));
    for (const MobilityEntry& m : log.mobility)
        if (!m.deleted && m.date == day)
            add(m.minute, "stretch", m.id, routineTitle(m_c->catalog(), m.routineId),
                QStringLiteral("%1 min").arg(m.minutes) + (m.reachRight >= 0 || m.reachLeft >= 0 ? QStringLiteral(" · reach test") : QString()));
    for (const BodyCheckIn& c : log.checkIns)
        if (!c.deleted && c.date == day) add(24 * 60, "checkin", c.id, QStringLiteral("Body check-in"), checkInMeta(c, bodyUnit(log.profile)));

    std::stable_sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) { return a.minute < b.minute; });
    QVariantList out;
    for (const Row& r : rows) out << r.map;
    return out;
}

QString LogVM::pauseOn(const QString& iso) const {
    const Date day = dateOf(iso);
    for (const PausePeriod& p : m_c->log().pauses)
        if (!p.deleted && p.start <= day && day <= p.end) return text::capitalized(toQt(p.reason));
    return {};
}

QVariantMap LogVM::entry(const QString& type, const QString& id, const QString& iso) const {
    const Log& log = m_c->log();
    const Unit user = log.profile.units;
    const Date day = dateOf(iso);
    QVariantMap out{{"type", type}, {"id", id}, {"iso", iso}, {"found", false}, {"title", QString()},
                    {"meta", dayLabel(day)}, {"sets", QVariantList()}, {"lines", QStringList()}};
    QSet<QString> prs;
    for (const Id& pr : stats::personalRecords(log)) prs.insert(toQt(pr));
    auto rowsOf = [&](const std::vector<const StrengthSet*>& sets) {
        QVariantList rows;
        for (const StrengthSet* s : sets) rows << setRow(*s, m_c->catalog(), user, prs);
        return rows;
    };
    auto found = [&](const QString& title, const QString& meta) {
        out["found"] = true;
        out["title"] = title;
        out["meta"] = meta.isEmpty() ? dayLabel(day) : dayLabel(day) + " · " + meta;
    };

    if (type == "session") {
        const Session* s = findById(log.sessions, id.toStdString());
        if (!s) return out;
        found(toQt(s->title), sessionMeta(log, *s, user));
        out["sets"] = rowsOf(setsOfSession(log, s->id));
        QStringList lines;
        if (const CardioEntry* c = cardioOfSession(log, s->id)) {
            lines << text::cardio(*c, user);
            if (c->feel == "easy") lines << QStringLiteral("Felt: too easy");
            else if (c->feel == "right") lines << QStringLiteral("Felt: about right");
            else if (c->feel == "hard") lines << QStringLiteral("Felt: too hard");
        }
        out["lines"] = lines;
    } else if (type == "sets") {
        const auto loose = looseSets(log, day);
        if (loose.empty()) return out;
        found(QStringLiteral("Strength"), QStringLiteral("%1 %2").arg(loose.size()).arg(loose.size() == 1 ? "set" : "sets"));
        out["sets"] = rowsOf(loose);
    } else if (type == "cardio") {
        const CardioEntry* c = findById(log.cardio, id.toStdString());
        if (!c) return out;
        found(text::capitalized(toQt(c->kind)), text::cardio(*c, user));
    } else if (type == "stretch") {
        const MobilityEntry* m = findById(log.mobility, id.toStdString());
        if (!m) return out;
        found(routineTitle(m_c->catalog(), m->routineId), QStringLiteral("%1 min").arg(m->minutes));
        QStringList lines;
        if (m->reachRight >= 0) lines << QStringLiteral("Reach, right hand on top: %1 cm").arg(m->reachRight);
        if (m->reachLeft >= 0) lines << QStringLiteral("Reach, left hand on top: %1 cm").arg(m->reachLeft);
        out["lines"] = lines;
    } else if (type == "checkin") {
        const BodyCheckIn* c = findById(log.checkIns, id.toStdString());
        if (!c) return out;
        found(QStringLiteral("Body check-in"), checkInMeta(*c, bodyUnit(log.profile)));
    }
    return out;
}

QVariantMap LogVM::setInfo(const QString& id) const {
    const Log& log = m_c->log();
    const Unit user = log.profile.units;
    const StrengthSet* s = findById(log.sets, id.toStdString());
    if (!s) return {{"id", QString()}};
    return {{"id", id}, {"exerciseId", toQt(s->exerciseId)}, {"name", toQt(m_c->catalog().exerciseName(s->exerciseId))},
            {"timed", s->timed()}, {"weight", text::inUnit(s->weight, s->unit, user)}, {"reps", s->reps},
            {"seconds", s->seconds}, {"rir", s->rir}, {"type", toQt(s->type)}, {"note", toQt(s->note)},
            {"step", weightStep(user)}, {"text", text::set(*s, user)}};
}

QVariantMap LogVM::lastSet(const QString& exerciseId) const {
    const Log& log = m_c->log();
    const Unit user = log.profile.units;
    const Exercise* e = m_c->catalog().exercise(exerciseId.toStdString());
    const bool timed = e && e->kind == "hold";
    QVariantMap out{{"timed", timed}, {"weight", e ? text::inUnit(e->startWeightLb, Unit::Lb, user) : 0.0},
                    {"reps", e ? e->repsLow : 8}, {"seconds", e && e->seconds > 0 ? e->seconds : 30},
                    {"step", weightStep(user)}, {"lastText", QString()}};
    const std::vector<StrengthSet> last = stats::lastSets(log, exerciseId.toStdString());
    if (last.empty()) return out;
    const StrengthSet& s = last.back();
    out["timed"] = s.timed();
    out["weight"] = text::inUnit(s.weight, s.unit, user);
    if (s.timed()) out["seconds"] = s.seconds;
    else out["reps"] = s.reps;
    out["lastText"] = QStringLiteral("Last time (%1): %2").arg(dayLabel(s.date), text::set(s, user));
    return out;
}

bool LogVM::updateSet(const QString& id, const QVariantMap& f) {
    const StrengthSet* old = findById(m_c->log().sets, id.toStdString());
    if (!old) return false;
    const Unit user = m_c->log().profile.units;
    StrengthSet s = *old;
    if (f.contains("weight")) {
        const double w = f.value("weight").toDouble();
        // Unchanged on screen → keep the record exactly as entered; else it is a new entry in the user's unit.
        if (w != text::inUnit(old->weight, old->unit, user)) { s.weight = w; s.unit = user; }
    }
    if (f.contains("reps")) s.reps = f.value("reps").toInt();
    if (f.contains("seconds")) s.seconds = f.value("seconds").toInt();
    if (f.contains("rir")) s.rir = f.value("rir").toInt();
    if (f.contains("type")) s.type = f.value("type").toString().toStdString();
    if (f.contains("note")) s.note = f.value("note").toString().trimmed().toStdString();
    // The set rules (ADR-003): a real weight, and reps or seconds.
    if (s.weight < 0 || s.weight > 2500 || s.reps < 0 || s.reps > 1000 || s.seconds < 0 || s.seconds > 36000) return false;
    if (s.reps == 0 && s.seconds == 0) return false;
    if (s.rir > 10) s.rir = 10;
    m_c->change(QStringLiteral("Edit set"), [&](Log& log) {
        if (StrengthSet* target = findById(log.sets, s.id)) *target = m_c->stamped(s);
    });
    return true;
}

bool LogVM::deleteSet(const QString& id) {
    if (!findById(m_c->log().sets, id.toStdString())) return false;
    const qint64 now = m_c->nowMs();
    m_c->change(QStringLiteral("Delete set"), [&](Log& log) {
        if (StrengthSet* s = findById(log.sets, id.toStdString())) bury(*s, now);
    });
    return true;
}

bool LogVM::deleteEntry(const QString& type, const QString& id, const QString& iso) {
    if (!entry(type, id, iso).value("found").toBool()) return false;
    const qint64 now = m_c->nowMs();
    const Id rid = id.toStdString();
    const Date day = dateOf(iso);
    m_c->change(QStringLiteral("Delete entry"), [&](Log& log) {
        if (type == "session") {
            if (Session* s = findById(log.sessions, rid)) bury(*s, now);
            for (StrengthSet& s : log.sets) if (!s.deleted && s.sessionId == rid) bury(s, now);
            for (CardioEntry& c : log.cardio) if (!c.deleted && c.sessionId == rid) bury(c, now);
            for (SessionReview& r : log.reviews) if (!r.deleted && r.sessionId == rid) bury(r, now);
        } else if (type == "sets") {
            std::vector<Id> ids;
            for (const StrengthSet* s : looseSets(log, day)) ids.push_back(s->id);
            for (const Id& sid : ids) if (StrengthSet* s = findById(log.sets, sid)) bury(*s, now);
        } else if (type == "cardio") {
            if (CardioEntry* c = findById(log.cardio, rid)) bury(*c, now);
        } else if (type == "stretch") {
            if (MobilityEntry* m = findById(log.mobility, rid)) bury(*m, now);
        } else if (type == "checkin") {
            if (BodyCheckIn* c = findById(log.checkIns, rid)) bury(*c, now);
        }
    });
    return true;
}

bool LogVM::addSets(const QString& iso, const QString& exerciseId, double weight, int reps, int seconds, int count) {
    const Date day = dateOf(iso, m_c->today());
    if (exerciseId.isEmpty() || count < 1 || count > 20 || weight < 0 || weight > 2500) return false;
    if ((reps < 1 && seconds < 1) || reps > 1000 || seconds > 36000) return false;
    const Unit user = m_c->log().profile.units;
    const bool isToday = day == m_c->today();
    m_c->change(QStringLiteral("Add sets"), [&](Log& log) {
        // Join the day's last strength session, or start a hand-logged one.
        Id sessionId;
        int minute = isToday ? m_c->minuteNow() : 12 * 60;
        for (const Session& s : stats::sessionsOn(log, day))
            if (s.kind == "strength") sessionId = s.id;
        if (sessionId.empty()) {
            Session s;
            s.date = day; s.minute = minute; s.title = "Strength"; s.kind = "strength"; s.situation = "normal";
            s = m_c->stamped(s);
            sessionId = s.id;
            log.sessions.push_back(s);
        } else {
            for (const StrengthSet& s : log.sets)
                if (!s.deleted && s.sessionId == sessionId) minute = std::max(minute, s.minute + 1);
            if (!isToday) minute = std::min(minute, 1439);
        }
        for (int i = 0; i < count; ++i) {
            StrengthSet s;
            s.date = day; s.minute = std::min(1439, minute + i); s.sessionId = sessionId;
            s.exerciseId = exerciseId.toStdString();
            s.weight = weight; s.unit = user;
            if (seconds > 0) s.seconds = seconds; else s.reps = reps;
            log.sets.push_back(m_c->stamped(s));
        }
    });
    return true;
}

bool LogVM::addCardio(const QString& iso, int minutes, double speed, double incline, const QString& feel) {
    if (minutes < 1 || minutes > 1440 || speed < 0 || incline < 0) return false;
    const Date day = dateOf(iso, m_c->today());
    const Unit user = m_c->log().profile.units;
    const int minute = day == m_c->today() ? m_c->minuteNow() : 12 * 60;
    m_c->change(QStringLiteral("Add cardio"), [&](Log& log) {
        Session s;
        s.date = day; s.minute = minute; s.title = "Zone 2 walk"; s.kind = "cardio"; s.minutes = minutes; s.situation = "normal";
        s = m_c->stamped(s);
        log.sessions.push_back(s);
        CardioEntry c;
        c.date = day; c.minute = minute; c.sessionId = s.id; c.kind = "treadmill"; c.minutes = minutes;
        c.speedKmh = text::speedToKmh(speed, user); c.incline = incline; c.zone = "zone2"; c.feel = feel.toStdString();
        log.cardio.push_back(m_c->stamped(c));
    });
    return true;
}

bool LogVM::addSport(const QString& iso, const QString& name, int minutes, const QString& intensity) {
    if (minutes < 1 || minutes > 1440 || name.trimmed().isEmpty()) return false;
    const Date day = dateOf(iso, m_c->today());
    const int minute = day == m_c->today() ? m_c->minuteNow() : 12 * 60;
    m_c->change(QStringLiteral("Add %1").arg(name.toLower()), [&](Log& log) {
        Session s;
        s.date = day; s.minute = minute; s.title = name.trimmed().toStdString(); s.kind = "sport"; s.minutes = minutes;
        s = m_c->stamped(s);
        log.sessions.push_back(s);
        CardioEntry c;
        c.date = day; c.minute = minute; c.sessionId = s.id; c.kind = name.trimmed().toLower().toStdString();
        c.minutes = minutes; c.zone = intensity.toStdString();   // easy | medium | hard
        log.cardio.push_back(m_c->stamped(c));
    });
    return true;
}

bool LogVM::addStretch(const QString& iso, const QString& routineId, int minutes) {
    if (minutes < 1 || minutes > 600) return false;
    const Date day = dateOf(iso, m_c->today());
    const int minute = day == m_c->today() ? m_c->minuteNow() : 12 * 60;
    m_c->change(QStringLiteral("Add stretch"), [&](Log& log) {
        MobilityEntry m;
        m.date = day; m.minute = minute; m.routineId = routineId.toStdString(); m.minutes = minutes;
        log.mobility.push_back(m_c->stamped(m));
    });
    return true;
}

QString LogVM::sportName() const {
    const QString sport = toQt(m_c->log().profile.sport);
    return sport.isEmpty() ? QStringLiteral("Badminton") : text::capitalized(sport);
}

QVariantList LogVM::routines() const {
    QVariantList out;
    for (const Routine& r : m_c->catalog().routines) out << QVariantMap{{"id", toQt(r.id)}, {"title", toQt(r.title)}};
    out << QVariantMap{{"id", "cooldown"}, {"title", "Cool-down stretch"}};
    return out;
}

QString LogVM::speedUnit() const { return text::speedUnit(m_c->log().profile.units); }
