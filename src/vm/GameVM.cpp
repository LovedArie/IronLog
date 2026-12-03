#include "vm/GameVM.h"

#include <QCoreApplication>
#include <QFile>
#include <algorithm>
#include <cmath>
#include <map>
#include <set>

#include "core/Body.h"
#include "core/Game.h"
#include "core/Stats.h"
#include "services/Programs.h"
#include "services/QtConvert.h"

using namespace ironlog;

namespace {

const char* kDayNames[] = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};

QString capital(const std::string& s) {
    QString q = toQt(s);
    if (!q.isEmpty()) q[0] = q[0].toUpper();
    return q;
}

QString agoText(Date day, Date today) {
    const long n = today.toDayNumber() - day.toDayNumber();
    if (n <= 0) return QStringLiteral("today");
    if (n == 1) return QStringLiteral("yesterday");
    return QStringLiteral("%1 days ago").arg(n);
}

QString jointLabel(Joint j, Side side) {
    QString text = toString(j);
    if (side != Side::Both) text += QStringLiteral(" (%1)").arg(QString(toString(side)).toLower());
    return text;
}

QString kindLabel(PainKind k) {
    switch (k) {
    case PainKind::Session: return QStringLiteral("during a session");
    case PainKind::FlareUp: return QStringLiteral("flare-up");
    case PainKind::NextMorning: return QStringLiteral("next morning");
    case PainKind::WeeklyRating: return QStringLiteral("weekly rating");
    case PainKind::RedFlagCleared: return QStringLiteral("cleared by a professional");
    }
    return {};
}

// What each stage allows, in words (arc42 §8.18).
QString stageText(int stage) {
    switch (stage) {
    case 1: return QStringLiteral("Gentle moves only: low stress on this joint");
    case 2: return QStringLiteral("Medium stress is fine; no deep or fast loading yet");
    case 3: return QStringLiteral("Almost everything; build up slowly");
    default: return QStringLiteral("Everything is open");
    }
}

// Stretch areas (data/stretches.json) that cover a skill's body part.
QStringList areasOf(Skill s) {
    switch (s) {
    case Skill::Legs: return {"Quads", "Hamstrings", "Glutes", "Hip flexors", "Calves", "Inner thighs", "Shins & ankles", "Feet"};
    case Skill::Shoulders: return {"Shoulders", "Back of shoulder"};
    case Skill::Arms: return {"Forearms", "Triceps & lats"};
    case Skill::Chest: return {"Chest"};
    case Skill::Back: return {"Lower back", "Spine", "Lats", "Neck", "Spine rotation", "Triceps & lats"};
    case Skill::Core: return {"Obliques", "Spine rotation", "Spine"};
    default: return {};
    }
}

// Where a joint sits on the body map (base-diagram pixels; front view, the
// figure's right is on your left). The lower back is on the back view.
QList<QPoint> pinPoints(Joint j, Side side) {
    QPoint right, left;
    switch (j) {
    case Joint::Knee: right = {300, 548}; left = {432, 548}; break;
    case Joint::Hip: right = {318, 372}; left = {412, 372}; break;
    case Joint::Ankle: right = {296, 722}; left = {436, 722}; break;
    case Joint::Shoulder: right = {262, 165}; left = {466, 165}; break;
    case Joint::Wrist: right = {205, 362}; left = {525, 362}; break;
    case Joint::Neck: return {{364, 118}};
    case Joint::LowerBack: return {{832, 330}};
    }
    if (side == Side::Right) return {right};
    if (side == Side::Left) return {left};
    return {right, left};
}

bool inWeek(Date d, Date monday) { return d >= monday && d <= monday.addDays(6); }

QString pauseLabel(const std::string& reason) { return capital(reason); }

QVariantMap stateMap(const game::SkillState& s, Date today) {
    const bool minutes = s.skill == Skill::Stamina || s.skill == Skill::Mobility;
    return {
        {"name", toString(s.skill)},
        {"level", s.level},
        {"xp", static_cast<int>(std::floor(s.intoLevel + 1e-9))},
        {"cost", static_cast<int>(s.levelCost)},
        {"progress", s.levelCost > 0 ? s.intoLevel / s.levelCost : 0.0},
        {"toNext", s.toNext},
        {"unit", minutes ? "minutes" : "sets"},
        {"comeback", s.comeback},
        {"fading", s.fading},
        {"fadesInDays", s.fadesInDays},
        {"trained", s.trained},
        {"lastDate", s.trained ? isoOf(s.lastXp) : QString()},
        {"daysSince", s.trained ? static_cast<int>(today.toDayNumber() - s.lastXp.toDayNumber()) : -1},
        {"body", !minutes},
    };
}

} // namespace

GameVM::GameVM(QObject* parent) : QObject(parent), m_c(Controller::instance()) { Q_ASSERT(m_c); }

int GameVM::maxTokens() const { return game::balance().maxTokens; }
int GameVM::rulesVersion() const { return game::balance().version; }

// ---- levels -----------------------------------------------------------------

QVariantMap GameVM::skillMap(int index) const {
    const Date today = m_c->today();
    const game::SkillSheet sheet = game::computeSheet(m_c->log(), m_c->catalog(), today);
    return stateMap(sheet.skills[static_cast<std::size_t>(index)], today);
}

QVariantMap GameVM::sheet() const {
    const Date today = m_c->today();
    const game::SkillSheet sheet = game::computeSheet(m_c->log(), m_c->catalog(), today);
    QVariantList skills;
    for (const game::SkillState& s : sheet.skills) skills << stateMap(s, today);
    return {{"totalLevel", sheet.totalLevel}, {"skills", skills}};
}

QVariantMap GameVM::fadingNotice() const {
    const Date today = m_c->today();
    const game::SkillSheet sheet = game::computeSheet(m_c->log(), m_c->catalog(), today);
    // The most urgent one: already fading first, then the fewest days left.
    const game::SkillState* pick = nullptr;
    int pickDays = 99;
    for (const game::SkillState& s : sheet.skills) {
        const int days = s.fading ? 0 : s.fadesInDays;
        if (days < 0) continue;
        if (!pick || days < pickDays) { pick = &s; pickDays = days; }
    }
    if (!pick) return {};
    return {{"skill", toString(pick->skill)}, {"days", pickDays},
            {"daysSince", static_cast<int>(today.toDayNumber() - pick->lastXp.toDayNumber())}};
}

QVariantMap GameVM::skill(const QString& name) const {
    Skill skill;
    if (!skillFromString(name.toStdString(), skill)) return {};
    const Log& log = m_c->log();
    const Catalog& cat = m_c->catalog();
    const Date today = m_c->today();
    const Date monday = today.mondayOfWeek();
    const int index = static_cast<int>(skill);
    const Unit unit = log.profile.units;
    QVariantMap out = skillMap(index);
    const int weekXp = game::xpOnDays(log, cat, monday, monday.addDays(6), today, index);

    if (skill == Skill::Stamina) {
        int minutes = 0;
        QVariantList entries;
        std::vector<const CardioEntry*> all;
        for (const CardioEntry& c : log.cardio)
            if (!c.deleted && c.date <= today) all.push_back(&c);
        std::stable_sort(all.begin(), all.end(), [](const CardioEntry* a, const CardioEntry* b) { return earlier(*b, *a); });
        std::map<std::string, int> kinds;
        QVariantList weeks{0, 0, 0, 0};
        for (const CardioEntry* c : all) {
            const long back = (monday.toDayNumber() - c->date.mondayOfWeek().toDayNumber()) / 7;
            if (back >= 0 && back < 4) {
                weeks[3 - static_cast<int>(back)] = weeks[3 - static_cast<int>(back)].toInt() + c->minutes;
                kinds[c->kind] += c->minutes;
            }
            if (!inWeek(c->date, monday)) continue;
            minutes += c->minutes;
            const Session* s = findById(log.sessions, c->sessionId);
            QString text = QStringLiteral("%1 min").arg(c->minutes);
            if (c->speedKmh > 0) {
                text += unit == Unit::Kg ? QStringLiteral(" · %1 km/h").arg(c->speedKmh, 0, 'f', 1)
                                         : QStringLiteral(" · %1 mph").arg(c->speedKmh / 1.609344, 0, 'f', 1);
                if (c->incline > 0) text += QStringLiteral(" · %1 %").arg(c->incline, 0, 'g', 3);
            }
            entries << QVariantMap{{"title", s ? toQt(s->title) : capital(c->kind)}, {"date", dayLabel(c->date)}, {"text", text}};
        }
        QVariantList kindList;
        for (const auto& k : kinds) kindList << QVariantMap{{"name", capital(k.first)}, {"minutes", k.second}};
        QVariantList tests;
        const GoalTest* gassed = nullptr;
        for (const GoalTest& g : log.goalTests)
            if (!g.deleted && g.testId == "gassed" && (!gassed || gassed->date < g.date)) gassed = &g;
        if (gassed)
            tests << QVariantMap{{"name", "Time before gassed"},
                                 {"text", QStringLiteral("%1 %2 · %3").arg(gassed->value, 0, 'g', 4).arg(toQt(gassed->unit), dayLabel(gassed->date))}};
        out["week"] = QVariantMap{{"minutes", minutes}, {"sessions", entries.size()}, {"xp", weekXp}};
        out["entries"] = entries;
        out["weeks"] = weeks;
        out["weeksUnit"] = "min";
        out["kinds"] = kindList;
        out["tests"] = tests;
        return out;
    }

    if (skill == Skill::Mobility) {
        int minutes = 0;
        std::set<long> mornings;
        QVariantList weeks{0, 0, 0, 0};
        QVariantList right, left;
        std::vector<const MobilityEntry*> all;
        for (const MobilityEntry& m : log.mobility)
            if (!m.deleted && m.date <= today) all.push_back(&m);
        std::stable_sort(all.begin(), all.end(), [](const MobilityEntry* a, const MobilityEntry* b) { return earlier(*a, *b); });
        for (const MobilityEntry* m : all) {
            const long back = (monday.toDayNumber() - m->date.mondayOfWeek().toDayNumber()) / 7;
            if (back >= 0 && back < 4) weeks[3 - static_cast<int>(back)] = weeks[3 - static_cast<int>(back)].toInt() + m->minutes;
            if (m->reachRight >= 0) right << m->reachRight;
            if (m->reachLeft >= 0) left << m->reachLeft;
            if (!inWeek(m->date, monday)) continue;
            minutes += m->minutes;
            if (m->routineId == "morning") mornings.insert(m->date.toDayNumber());
        }
        QVariantList reach;
        const auto tail = [](QVariantList v) { return v.size() > 8 ? v.mid(v.size() - 8) : v; };
        if (!right.isEmpty())
            reach << QVariantMap{{"name", "Right hand on top"}, {"values", tail(right)}, {"text", QStringLiteral("%1 cm").arg(right.last().toInt())}};
        if (!left.isEmpty())
            reach << QVariantMap{{"name", "Left hand on top"}, {"values", tail(left)}, {"text", QStringLiteral("%1 cm").arg(left.last().toInt())}};
        out["week"] = QVariantMap{{"minutes", minutes}, {"mornings", static_cast<int>(mornings.size())}, {"xp", weekXp}};
        out["weeks"] = weeks;
        out["weeksUnit"] = "min";
        out["reach"] = reach;
        return out;
    }

    // ---- a body part ----
    const auto trains = [&](const StrengthSet& s) -> const Exercise* {
        if (s.deleted || s.type == "warmup" || s.date > today) return nullptr;
        const Exercise* e = cat.exercise(s.exerciseId);
        if (!e) return nullptr;
        if (e->skill == skill) return e;
        for (const std::string& m : e->mainMuscles) if (skillOfMuscle(m) == skill) return e;
        for (const std::string& m : e->helperMuscles) if (skillOfMuscle(m) == skill) return e;
        return nullptr;
    };

    // This week, and the last 4 weeks.
    QVariantList weeks;
    for (int back = 3; back >= 0; --back) {
        const double v = stats::weeklySkillSets(log, cat, monday.addDays(-7 * back))[static_cast<std::size_t>(index)];
        weeks << std::round(v * 2.0) / 2.0;
    }
    std::set<Id> weekSessions;
    std::map<Id, int> setsPerSession;
    const StrengthSet* lastSet = nullptr;
    for (const StrengthSet& s : log.sets) {
        if (!trains(s)) continue;
        if (inWeek(s.date, monday)) weekSessions.insert(s.sessionId.empty() ? toStd(isoOf(s.date)) : s.sessionId);
        if (!s.sessionId.empty()) ++setsPerSession[s.sessionId];
        if (!lastSet || earlier(*lastSet, s)) lastSet = &s;
    }
    out["week"] = QVariantMap{{"sets", weeks.last()}, {"sessions", static_cast<int>(weekSessions.size())}, {"xp", weekXp}};
    out["weeks"] = weeks;
    out["weeksUnit"] = "";

    // Per muscle against the program's target (main = 1, helper = ½).
    const Program& program = Programs::instance().of(log);
    const std::map<std::string, double> perMuscle = stats::weeklyMuscleSets(log, cat, today);
    QVariantList muscles;
    for (const std::string& key : allMuscleKeys()) {
        if (skillOfMuscle(key) != skill) continue;
        const auto it = perMuscle.find(key);
        const double sets = it == perMuscle.end() ? 0.0 : it->second;
        const stats::VolumeTarget target = program.targetFor(key);
        const stats::VolumeStatus status = stats::classify(sets, target);
        muscles << QVariantMap{{"name", toQt(muscleName(key))}, {"sets", sets}, {"low", target.low}, {"high", target.high},
                               {"status", status == stats::VolumeStatus::Below ? "below" : status == stats::VolumeStatus::Above ? "above" : "ok"}};
    }
    out["muscles"] = muscles;

    if (lastSet) {
        const Session* s = findById(log.sessions, lastSet->sessionId);
        out["last"] = QVariantMap{{"title", s ? toQt(s->title) : toQt(cat.exerciseName(lastSet->exerciseId))},
                                  {"date", dayLabel(lastSet->date)}, {"ago", agoText(lastSet->date, today)}};
    }

    // Strength (e1RM over 4 weeks) and endurance (best hold / bodyweight reps).
    const Date from = today.addDays(-27);
    const QString unitName = toString(unit);
    QVariantList lifts, holds;
    for (const Exercise& e : cat.exercises) {
        if (e.skill != skill) continue;
        QVariantList values;
        bool loaded = false;   // bodyweight moves have no 1RM: they go under Endurance
        for (const StrengthSet& s : stats::setsOf(log, e.id))
            if (s.weight > 0 && !s.timed()) { loaded = true; break; }
        if (loaded)
        for (const stats::ProgressPoint& p : stats::e1rmHistory(log, e.id))
            if (p.date >= from && p.date <= today && p.value > 0) values << std::round(fromKg(p.value, unit) * 10.0) / 10.0;
        if (!values.isEmpty()) {
            const double last = values.last().toDouble(), change = last - values.first().toDouble();
            lifts << QVariantMap{{"name", toQt(e.name)}, {"values", values},
                                 {"text", QStringLiteral("%1 %2").arg(QString::number(last, 'g', 4), unitName)},
                                 {"change", QStringLiteral("%1%2").arg(change >= 0 ? "+" : "−").arg(QString::number(std::fabs(change), 'g', 3))}};
            continue;
        }
        int bestHold = 0, bestReps = 0;
        for (const StrengthSet& s : stats::setsOf(log, e.id)) {
            if (s.date < from || s.date > today || s.type == "warmup") continue;
            if (s.timed()) bestHold = std::max(bestHold, s.seconds);
            else if (s.weight <= 0) bestReps = std::max(bestReps, s.reps);
        }
        if (bestHold > 0) holds << QVariantMap{{"name", toQt(e.name)}, {"text", QStringLiteral("best hold %1 s").arg(bestHold)}};
        else if (bestReps > 0) holds << QVariantMap{{"name", toQt(e.name)}, {"text", QStringLiteral("best %1 reps").arg(bestReps)}};
    }
    out["lifts"] = lifts;
    out["holds"] = holds;

    // Stretches that cover this part.
    const QStringList areas = areasOf(skill);
    QStringList stretches;
    for (const Stretch& s : cat.stretches)
        if (areas.contains(toQt(s.area))) stretches << toQt(s.name);
    out["stretches"] = stretches.join(QStringLiteral(" · "));

    // Limits, pain and joints.
    const body::State state = body::currentState(log, today);
    QVariantList limits, joints;
    QStringList jointNames;
    for (Joint j : jointsOfSkill(skill)) {
        jointNames << toString(j);
        const Limitation* lim = body::limitationOf(log, j);
        const body::JointState& js = state.at(j);
        if (lim)
            limits << QVariantMap{{"joint", toString(j)}, {"side", toString(lim->side)}, {"stage", js.stage},
                                  {"label", jointLabel(j, lim->side)}, {"text", stageText(js.stage)}};
        const std::vector<PainReport> reports = body::painLog(log, j);
        if (reports.empty() && !lim) continue;
        QVariantList levels;
        for (std::size_t i = reports.size() > 6 ? reports.size() - 6 : 0; i < reports.size(); ++i) levels << reports[i].level;
        QVariantMap row{{"joint", toString(j)},
                        {"label", jointLabel(j, lim ? lim->side : reports.back().side)},
                        {"stage", lim ? js.stage : 0},
                        {"lowered", lim && js.stage < js.baseStage},
                        {"baseStage", js.baseStage},
                        {"redFlag", js.redFlag},
                        {"levels", levels}};
        if (!reports.empty()) {
            const PainReport& last = reports.back();
            QString text = QStringLiteral("Last: %1/10 · %2").arg(last.level).arg(kindLabel(last.kind));
            if (!last.exerciseId.empty()) text += QStringLiteral(" (%1)").arg(toQt(cat.exerciseName(last.exerciseId)));
            text += QStringLiteral(" · %1").arg(dayLabel(last.date));
            row["last"] = text;
        } else {
            row["last"] = QStringLiteral("No pain reported");
        }
        joints << row;
    }
    out["limits"] = limits;
    out["joints"] = joints;
    out["jointNames"] = jointNames;

    // Recent sessions that trained it.
    std::vector<const Session*> sessions;
    for (const Session& s : log.sessions)
        if (!s.deleted && s.date <= today && setsPerSession.count(s.id)) sessions.push_back(&s);
    std::stable_sort(sessions.begin(), sessions.end(), [](const Session* a, const Session* b) { return earlier(*b, *a); });
    QVariantList recent;
    for (std::size_t i = 0; i < sessions.size() && i < 4; ++i)
        recent << QVariantMap{{"date", dayLabel(sessions[i]->date)}, {"title", toQt(sessions[i]->title)},
                              {"text", QStringLiteral("%1 sets").arg(setsPerSession[sessions[i]->id])}};
    out["recent"] = recent;
    return out;
}

// ---- body map ---------------------------------------------------------------

QVariantMap GameVM::bodyMap() const {
    const Date today = m_c->today();
    const game::SkillSheet sheet = game::computeSheet(m_c->log(), m_c->catalog(), today);
    QVariantMap areas;
    for (const game::SkillState& s : sheet.skills) {
        if (s.skill == Skill::Stamina || s.skill == Skill::Mobility) continue;
        // One hue, light → dark: level 1 = 0.23, level 12 and up = 1.
        areas[toString(s.skill)] = QVariantMap{{"level", s.level}, {"fading", s.fading || s.fadesInDays > 0},
                                               {"shade", std::min(1.0, 0.16 + 0.07 * s.level)}};
    }
    QVariantList pins;
    for (const body::Pin& p : body::pins(m_c->log(), today)) {
        const QString text = QStringLiteral("%1: pain %2/10%3").arg(jointLabel(p.joint, p.side)).arg(p.level)
                                 .arg(p.flagged ? QStringLiteral(", red flag") : QString());
        for (const QPoint& at : pinPoints(p.joint, p.side))
            pins << QVariantMap{{"joint", toString(p.joint)}, {"side", toString(p.side)}, {"skill", toString(skillOfJoint(p.joint))},
                                {"level", p.level}, {"flagged", p.flagged}, {"text", text}, {"x", at.x()}, {"y", at.y()}};
    }
    return {{"areas", areas}, {"pins", pins}};
}

QString GameVM::skillAt(int x, int y) const {
    if (m_key.isNull()) {
        const QString rel = QStringLiteral("/game/ironlog-bodymap-key.png");
        for (const QString& root : {QStringLiteral(":/assets"), QCoreApplication::applicationDirPath() + "/assets",
                                    QStringLiteral(IRONLOG_SOURCE_DIR "/assets")}) {
            if (QFile::exists(root + rel) && m_key.load(root + rel)) break;
        }
        if (m_key.isNull()) return {};
    }
    // The key is 1200 × 800; look around the point so thin lines between muscles still hit.
    const int px = x * m_key.width() / 1200, py = y * m_key.height() / 800;
    static const QPoint around[] = {{0, 0}, {-4, 0}, {4, 0}, {0, -4}, {0, 4}, {-8, 0}, {8, 0}, {0, -8}, {0, 8}};
    for (const QPoint& d : around) {
        const QPoint p(px + d.x(), py + d.y());
        if (!m_key.rect().contains(p)) continue;
        const QColor c = m_key.pixelColor(p);
        const bool r = c.red() > 200, g = c.green() > 200, b = c.blue() > 200;
        const bool r0 = c.red() < 60, g0 = c.green() < 60, b0 = c.blue() < 60;
        if (r0 && g0 && b) return "Arms";
        if (r && g && b0) return "Shoulders";
        if (r0 && g && b0) return "Chest";
        if (r0 && g && b) return "Back";
        if (r && g0 && b) return "Core";
        if (r && g0 && b0) return "Legs";
    }
    return {};
}

// ---- quest, streak, tokens --------------------------------------------------

QVariantMap GameVM::quest() const {
    const game::Quest q = game::weeklyQuest(Programs::instance().of(m_c->log()), m_c->log(), m_c->today());
    QVariantList items;
    for (const program::WeekItem& i : q.items)
        items << QVariantMap{{"title", toQt(i.title)}, {"kind", toQt(i.kind)}, {"done", i.done}};
    const int total = static_cast<int>(q.items.size());
    return {{"items", items}, {"done", q.done}, {"total", total}, {"complete", q.complete}, {"none", q.none},
            {"pauseReason", toQt(q.pauseReason)}, {"progress", total > 0 ? static_cast<double>(q.done) / total : 0.0}};
}

int GameVM::streak() const {
    return game::streak(Programs::instance().of(m_c->log()), m_c->log(), m_c->today()).weeks;
}

int GameVM::tokens() const {
    return game::streak(Programs::instance().of(m_c->log()), m_c->log(), m_c->today()).tokens;
}

void GameVM::settleTokens() {
    const game::Streak s = game::streak(Programs::instance().of(m_c->log()), m_c->log(), m_c->today());
    if (s.toSpend.empty()) return;
    m_c->changeQuietly([&](Log& log) {
        for (const Date& week : s.toSpend) {
            RestTokenUse use;
            use.week = week;
            log.tokenUses.push_back(m_c->stamped(use));
        }
    });
}

// ---- reward -----------------------------------------------------------------

QString GameVM::reward() const {
    const UserReward* latest = nullptr;
    for (const UserReward& r : m_c->log().rewards)
        if (!r.deleted && (!latest || latest->updatedAt <= r.updatedAt)) latest = &r;
    return latest ? toQt(latest->text) : QString();
}

void GameVM::setReward(const QString& text) {
    const QString clean = text.trimmed();
    if (clean == reward()) return;
    m_c->change(QStringLiteral("Change reward"), [&](Log& log) {
        UserReward r;
        r.text = clean.toStdString();
        r.since = m_c->today();
        log.rewards.push_back(m_c->stamped(r));
    });
}

// ---- pauses -----------------------------------------------------------------

int GameVM::pauseCap(const QString& reason) const { return game::pauseCap(reason.toStdString()); }

QString GameVM::pauseQuestText(const QString& reason) const {
    const Program& p = Programs::instance().of(m_c->log());
    if (reason == "exams") return QStringLiteral("Weekly target: %1 strength + %2 cardio.").arg(p.examStrength).arg(p.examCardio);
    if (reason == "travel") return QStringLiteral("Weekly target: 1 session, any kind.");
    return QStringLiteral("No weekly target: rest is the plan.");
}

QVariantMap GameVM::pause() const {
    const Date today = m_c->today();
    const PausePeriod* p = game::pauseOn(m_c->log(), today);
    if (!p) return {{"active", false}};
    const Date end = game::pauseEnd(*p);
    const Program& program = Programs::instance().of(m_c->log());
    QString quest = QStringLiteral("no quest");
    if (p->reason == "exams") quest = QStringLiteral("quest: %1 strength + %2 cardio").arg(program.examStrength).arg(program.examCardio);
    else if (p->reason == "travel") quest = QStringLiteral("quest: 1 session");
    return {{"active", true}, {"reason", toQt(p->reason)}, {"label", pauseLabel(p->reason)},
            {"start", isoOf(p->start)}, {"end", isoOf(end)}, {"endLabel", dayMonthLabel(end)},
            {"days", static_cast<int>(end.toDayNumber() - p->start.toDayNumber()) + 1},
            {"daysLeft", static_cast<int>(end.toDayNumber() - today.toDayNumber()) + 1},
            {"questText", quest}};
}

void GameVM::startPause(const QString& reason, int days) {
    const std::string r = reason.toLower().toStdString();
    const int n = std::max(1, std::min(days, game::pauseCap(r)));
    const Date today = m_c->today();
    m_c->change(QStringLiteral("Start pause"), [&](Log& log) {
        // One pause at a time: a running one ends yesterday.
        for (PausePeriod& p : log.pauses) {
            if (p.deleted || p.start > today || game::pauseEnd(p) < today) continue;
            if (p.start == today) p.deleted = true;
            else p.end = today.addDays(-1);
            p.updatedAt = m_c->nowMs();
        }
        PausePeriod p;
        p.start = today;
        p.end = today.addDays(n - 1);
        p.reason = r;
        log.pauses.push_back(m_c->stamped(p));
    });
}

void GameVM::endPause() {
    const Date today = m_c->today();
    if (!game::pauseOn(m_c->log(), today)) return;
    m_c->change(QStringLiteral("End pause"), [&](Log& log) {
        for (PausePeriod& p : log.pauses) {
            if (p.deleted || p.start > today || game::pauseEnd(p) < today) continue;
            if (p.start == today) p.deleted = true;
            else p.end = today.addDays(-1);
            p.updatedAt = m_c->nowMs();
        }
    });
}

int GameVM::crammingThisWeek() const {
    const Date monday = m_c->today().mondayOfWeek();
    int n = 0;
    for (const Session& s : m_c->log().sessions)
        if (!s.deleted && s.situation == "cramming" && inWeek(s.date, monday)) ++n;
    return n;
}

bool GameVM::pauseOffer() const {
    const Date today = m_c->today();
    if (crammingThisWeek() < 3 || game::pauseOn(m_c->log(), today)) return false;
    const auto& kv = m_c->log().profile.kv;
    const auto it = kv.find("game.pauseOfferDismissed");
    return it == kv.end() || it->second != today.mondayOfWeek().toIso();
}

void GameVM::dismissPauseOffer() {
    m_c->changeQuietly([&](Log& log) {
        log.profile.kv["game.pauseOfferDismissed"] = m_c->today().mondayOfWeek().toIso();
        log.profile.updatedAt = m_c->nowMs();
    });
}

// ---- XP of plans, sessions, days --------------------------------------------

int GameVM::previewXp(const QVariantList& plan) const {
    std::vector<std::pair<std::string, int>> items;
    for (const QVariant& v : plan) {
        const QVariantMap m = v.toMap();
        const QString id = m.contains("exerciseId") ? m.value("exerciseId").toString() : m.value("id").toString();
        items.push_back({id.toStdString(), m.value("sets", 1).toInt()});
    }
    return game::previewXp(m_c->catalog(), items);
}

int GameVM::sessionXp(const QString& sessionId) const {
    return game::sessionGain(m_c->log(), m_c->catalog(), sessionId.toStdString(), m_c->today()).total;
}

int GameVM::xpOn(const QString& iso) const {
    const Date d = dateOf(iso, m_c->today());
    return game::xpOnDays(m_c->log(), m_c->catalog(), d, d, m_c->today());
}

int GameVM::mobilityXp(int minutes) const { return minutes * game::balance().xpMobilityPerMin; }

QVariantMap GameVM::reveal(const QString& sessionId) const {
    const Log& log = m_c->log();
    const Date today = m_c->today();
    const std::string id = sessionId.toStdString();
    const game::SessionGain gain = game::sessionGain(log, m_c->catalog(), id, today);
    QVariantList skills;
    for (const game::SkillGain& g : gain.skills)
        skills << QVariantMap{{"skill", toString(g.skill)}, {"gained", g.gained},
                              {"levelBefore", g.levelBefore}, {"levelAfter", g.levelAfter}};
    QStringList prs;
    for (const std::string& e : gain.prs) prs << toQt(m_c->catalog().exerciseName(e));

    // Did THIS session finish the week's quest? Compare with the log without it.
    bool questComplete = false, tokenEarned = false;
    const Session* session = findById(log.sessions, id);
    const Program& program = Programs::instance().of(log);
    if (session && session->date.mondayOfWeek() == today.mondayOfWeek()
        && game::weeklyQuest(program, log, today).complete) {
        Log without = log;
        if (Session* s = findById(without.sessions, id)) s->deleted = true;
        questComplete = !game::weeklyQuest(program, without, today).complete;
        tokenEarned = questComplete && game::streak(program, without, today).tokens < game::balance().maxTokens;
    }
    return {{"total", gain.total}, {"skills", skills}, {"prs", prs},
            {"questComplete", questComplete}, {"reward", reward()}, {"tokenEarned", tokenEarned}};
}

// ---- You tab ----------------------------------------------------------------

QVariantList GameVM::heat(int weeks) const {
    const Date today = m_c->today();
    const std::map<long, int> active = stats::activeDays(m_c->log());
    const Date first = today.mondayOfWeek().addDays(-7 * (std::max(1, weeks) - 1));
    QVariantList out;
    for (int i = 0; i < 7 * std::max(1, weeks); ++i) {
        const Date d = first.addDays(i);
        const auto it = active.find(d.toDayNumber());
        out << QVariantMap{{"date", isoOf(d)}, {"level", it == active.end() ? 0 : std::min(3, it->second)}, {"future", d > today}};
    }
    return out;
}

QVariantList GameVM::unlocks() const {
    const Log& log = m_c->log();
    const body::State state = body::currentState(log, m_c->today());
    std::set<std::string> logged;
    for (const StrengthSet& s : log.sets)
        if (!s.deleted) logged.insert(s.exerciseId);
    QVariantList out;
    for (const Exercise& e : m_c->catalog().exercises) {
        if (logged.count(e.id) || e.pattern == "warmup" || e.pattern == "cardio" || !body::fits(e, state).ok) continue;
        // Open because of the stage a joint has reached: it needs exactly
        // the stress this stage allows, so one stage lower it was out.
        for (int j = 0; j < kJointCount; ++j) {
            const body::JointState& js = state.joints[static_cast<std::size_t>(j)];
            if (!js.limited || js.stage < 2 || e.stress[static_cast<std::size_t>(j)] != body::maxStress(js.stage)
                || body::maxStress(js.stage - 1) >= body::maxStress(js.stage)) continue;
            out << QVariantMap{{"id", toQt(e.id)}, {"name", toQt(e.name)},
                               {"reason", QStringLiteral("open at %1 stage %2").arg(QString(toString(static_cast<Joint>(j))).toLower()).arg(js.stage)}};
            break;
        }
        if (out.size() >= 6) break;
    }
    return out;
}

QVariantMap GameVM::programsCard() const {
    const Log& log = m_c->log();
    const Date today = m_c->today();
    const Program& program = Programs::instance().of(log);
    QString slots_;
    for (const std::string& s : program.slotOrder) slots_ += (slots_.isEmpty() ? "" : "/") + toQt(s);
    QString goalSub = QStringLiteral("Strength %1, %2 a week").arg(slots_).arg(program.count("strength"));
    if (program.count("cardio") > 0) goalSub += QStringLiteral(" · cardio %1 a week").arg(program.count("cardio"));

    // Cardio: the last easy walk says where the program is.
    const CardioEntry* lastWalk = nullptr;
    for (const CardioEntry& c : log.cardio)
        if (!c.deleted && c.date <= today && c.zone == "zone2" && (!lastWalk || earlier(*lastWalk, c))) lastWalk = &c;
    QString cardioSub = QStringLiteral("Zone 2 walks · start with the talk test");
    if (lastWalk) {
        cardioSub = QStringLiteral("Last: %1 min").arg(lastWalk->minutes);
        if (lastWalk->speedKmh > 0)
            cardioSub += log.profile.units == Unit::Kg ? QStringLiteral(" · %1 km/h").arg(lastWalk->speedKmh, 0, 'f', 1)
                                                       : QStringLiteral(" · %1 mph").arg(lastWalk->speedKmh / 1.609344, 0, 'f', 1);
        if (lastWalk->incline > 0) cardioSub += QStringLiteral(" · %1 %").arg(lastWalk->incline, 0, 'g', 3);
        cardioSub += QStringLiteral(" · %1").arg(dayLabel(lastWalk->date));
    }

    QString sportTitle = QStringLiteral("Sport · none"), sportSub = QStringLiteral("Pick one to protect its days");
    if (!log.profile.sport.empty()) {
        sportTitle = QStringLiteral("Sport · %1").arg(capital(log.profile.sport));
        QStringList days;
        for (int d : log.profile.sportDays)
            if (d >= 0 && d < 7) days << kDayNames[d];
        sportSub = (days.isEmpty() ? QStringLiteral("No fixed day") : days.join(", ")) + QStringLiteral(" · no hard legs the day before");
    }

    // Prehab: only with a limitation.
    const Limitation* first = nullptr;
    for (int j = 0; j < kJointCount && !first; ++j) first = body::limitationOf(log, static_cast<Joint>(j));
    const int prehabDone = program::doneInWeek(log, "prehab", today);
    const std::string limits = body::summary(log, today);

    return {
        {"goal", QVariantMap{{"id", toQt(program.id)}, {"name", toQt(program.name)}, {"sub", goalSub}}},
        {"cardio", QVariantMap{{"title", "Cardio"}, {"sub", cardioSub}}},
        {"sport", QVariantMap{{"title", sportTitle}, {"sub", sportSub}}},
        {"prehab", QVariantMap{{"show", first != nullptr},
                               {"title", first ? QStringLiteral("Prehab · %1").arg(QString(toString(first->joint)).toLower()) : QString()},
                               {"sub", QStringLiteral("%1 of %2 this week · ~10 min").arg(std::min(prehabDone, program.prehabPerWeek)).arg(program.prehabPerWeek)}}},
        {"limits", QVariantMap{{"sub", limits.empty() ? QStringLiteral("None — add one if a joint needs care") : toQt(limits)}}},
    };
}

QVariantList GameVM::programs() const {
    const std::string current = Programs::instance().of(m_c->log()).id;
    QVariantList out;
    for (const Program& p : Programs::instance().all()) {
        QString week = QStringLiteral("%1 strength").arg(p.count("strength"));
        if (p.count("cardio") > 0) week += QStringLiteral(" + %1 cardio a week").arg(p.count("cardio"));
        else week += QStringLiteral(" a week");
        out << QVariantMap{{"id", toQt(p.id)}, {"name", toQt(p.name)}, {"blurb", toQt(p.blurb)}, {"week", week}, {"current", p.id == current}};
    }
    return out;
}

void GameVM::setProgram(const QString& id) {
    const std::string wanted = id.toStdString();
    if (!Programs::instance().find(wanted) || m_c->log().profile.goalProgram == wanted) return;
    m_c->change(QStringLiteral("Change goal program"), [&](Log& log) {
        log.profile.goalProgram = wanted;
        log.profile.updatedAt = m_c->nowMs();
    });
}

bool GameVM::rulesChanged() {
    const std::string now = std::to_string(game::balance().version);
    const auto& kv = m_c->log().profile.kv;
    const auto it = kv.find("game.rulesVersion");
    if (it != kv.end() && it->second == now) return false;
    const bool changed = it != kv.end();   // first run: just remember the version
    m_c->changeQuietly([&](Log& log) {
        log.profile.kv["game.rulesVersion"] = now;
        log.profile.updatedAt = m_c->nowMs();
    });
    return changed;
}
