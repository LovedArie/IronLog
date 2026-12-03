#include "vm/ProfileVM.h"

#include <algorithm>
#include <cmath>

#include "core/Body.h"
#include "core/SampleData.h"
#include "services/Programs.h"
#include "services/QtConvert.h"

using namespace ironlog;

namespace {

const char* const kWeekdays[] = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};

struct SportName { const char* id; const char* name; };
const SportName kSports[] = {{"badminton", "Badminton"}, {"running", "Running"}, {"soccer", "Soccer"},
                             {"basketball", "Basketball"}, {"climbing", "Climbing"}};

struct Start { const char* id; const char* title; const char* subtitle; };
const Start kStarts[] = {{"month", "This month", "Your normal plan from day one"},
                         {"1-3", "1–3 months ago", ""},
                         {"3-12", "3–12 months ago", ""},
                         {"year", "Over a year ago, or never", ""}};

// Stage cards in "how does it feel" words (self-report, never a diagnosis).
// Index = stage. The knee has its own ladder (arc42 §8.18); the others use
// generic words until their ladder is written.
const char* const kKneeFeel[] = {"", "Squats to a box feel OK; lunges don't",
                                 "Lunges and goblet squats feel OK; split squats don't",
                                 "Split squats and deep squats feel OK; jumping doesn't",
                                 "Everything feels OK — I just want care"};
const char* const kFeel[] = {"", "Only gentle moves feel OK", "Most moves feel OK; heavy ones don't",
                             "Heavy moves feel OK; jumps and landings don't",
                             "Everything feels OK — I just want care"};
const char* const kKneeUse[] = {"", "Plans use: low knee stress — box squat, glute bridge, wall sit, low step-up. Kneeling moves get a pad.",
                                "Plans use stage 1 moves, plus reverse lunge, goblet squat, leg press, higher step-up, single-leg RDL.",
                                "Plans use stage 1–2 moves, plus Bulgarian split squat, deeper squats.",
                                "Plans use everything, incl. forward lunges; jumps only after a readiness gate."};

QVariantList intList(const std::vector<int>& v) {
    QVariantList out;
    for (int i : v) out << i;
    return out;
}

std::vector<int> sortedDays(const QVariantList& v) {
    std::vector<int> out;
    for (const QVariant& d : v) {
        const int i = d.toInt();
        if (i >= 0 && i <= 6 && std::find(out.begin(), out.end(), i) == out.end()) out.push_back(i);
    }
    std::sort(out.begin(), out.end());
    return out;
}

QString sideWord(const QString& side) { return side == "Both" ? QString() : " (" + side.toLower() + ")"; }

} // namespace

ProfileVM::ProfileVM(QObject* parent) : QObject(parent), m_c(Controller::instance()) {
    Q_ASSERT(m_c);
    beginDraft(false);
}

ProfileVM* ProfileVM::create(QQmlEngine*, QJSEngine*) { return new ProfileVM; }

// ---- first run ---------------------------------------------------------------

void ProfileVM::beginDraft(bool replay) {
    const Log& log = m_c->log();
    const Profile& p = log.profile;
    const Profile fresh = defaultProfile();
    QVariantMap d;
    // Safe defaults only: lb, Mon Wed Fri, Home, a common home kit, No, None.
    const Kit& home = replay && p.equipment.count("home") ? p.equipment.at("home") : fresh.equipment.at("home");
    QVariantList dumbbells;
    for (double w : home.dumbbells) dumbbells << w;
    d["units"] = replay ? QString(toString(p.units)) : QStringLiteral("lb");
    // "" = the scale uses the same unit as the weights
    d["bodyUnits"] = replay && bodyUnit(p) != p.units ? QString(toString(bodyUnit(p))) : QString();
    d["days"] = intList(replay && !p.days.empty() ? p.days : std::vector<int>{0, 2, 4});
    d["place"] = QStringLiteral("home");
    d["dumbbells"] = dumbbells;
    d["other"] = replay ? toQt(home.other) : QStringList{"Bands", "Mat"};
    d["care"] = QStringLiteral("no");
    d["joints"] = QVariantList();
    d["sport"] = QString();
    d["sportDays"] = QVariantList();
    // Never guessed on a first run: the goal, the starting point, the game.
    d["goal"] = QString();
    d["start"] = QString();
    d["game"] = QString();

    if (replay) {
        const auto kv = p.kv.find("places");
        if (kv != p.kv.end()) d["place"] = toQt(kv->second);
        d["goal"] = toQt(p.goalProgram);
        d["start"] = toQt(p.lastTrained == "never" ? std::string("year") : p.lastTrained);
        d["game"] = gameOn(log) ? QStringLiteral("on") : QStringLiteral("off");
        d["sport"] = toQt(p.sport);
        d["sportDays"] = intList(p.sportDays);
        QVariantList joints;
        for (int j = 0; j < kJointCount; ++j)
            if (const Limitation* l = body::limitationOf(log, static_cast<Joint>(j)))
                joints << QVariantMap{{"joint", toString(l->joint)}, {"side", toString(l->side)}, {"stage", l->stage}};
        d["joints"] = joints;
        if (!joints.isEmpty()) d["care"] = QStringLiteral("yes");
    }
    m_draft = d;
    emit draftChanged();
}

void ProfileVM::setDraft(const QString& key, const QVariant& value) {
    if (m_draft.value(key) == value) return;
    m_draft[key] = value;
    emit draftChanged();
}

void ProfileVM::toggleDraft(const QString& listKey, const QVariant& value) {
    QVariantList list = m_draft.value(listKey).toList();
    const auto same = [&](const QVariant& v) {
        return value.typeId() == QMetaType::QString ? v.toString() == value.toString() : v.toDouble() == value.toDouble();
    };
    const auto it = std::find_if(list.begin(), list.end(), same);
    if (it != list.end()) list.erase(it);
    else list << value;
    if (listKey != "other")
        std::sort(list.begin(), list.end(), [](const QVariant& a, const QVariant& b) { return a.toDouble() < b.toDouble(); });
    setDraft(listKey, list);
}

void ProfileVM::toggleJoint(const QString& joint) {
    QVariantList joints = m_draft.value("joints").toList();
    for (int i = 0; i < joints.size(); ++i) {
        if (joints[i].toMap().value("joint").toString() == joint) {
            joints.removeAt(i);
            setDraft("joints", joints);
            return;
        }
    }
    // A new joint starts at the most careful answer: both sides, stage 1.
    joints << QVariantMap{{"joint", joint}, {"side", "Both"}, {"stage", 1}};
    setDraft("joints", joints);
}

void ProfileVM::setJoint(int index, const QString& key, const QVariant& value) {
    QVariantList joints = m_draft.value("joints").toList();
    if (index < 0 || index >= joints.size()) return;
    QVariantMap j = joints[index].toMap();
    j[key] = value;
    joints[index] = j;
    setDraft("joints", joints);
}

bool ProfileVM::stepOk(const QString& step) const {
    if (step == "goal") return !m_draft.value("goal").toString().isEmpty();
    if (step == "days") return !m_draft.value("days").toList().isEmpty();
    if (step == "body") return m_draft.value("care").toString() == "no" || !m_draft.value("joints").toList().isEmpty();
    if (step == "start") return !m_draft.value("start").toString().isEmpty();
    if (step == "game") return !m_draft.value("game").toString().isEmpty();
    return true;
}

void ProfileVM::skip(const QString& step) {
    if (step == "body") {
        m_draft["care"] = QStringLiteral("no");
        m_draft["joints"] = QVariantList();
    } else if (step == "sport") {
        m_draft["sport"] = QString();
        m_draft["sportDays"] = QVariantList();
    }
    emit draftChanged();
}

QString ProfileVM::kitSummary(const QVariantList& dumbbells, const QStringList& other, const QString& unit) const {
    QStringList parts;
    if (!dumbbells.isEmpty()) {
        const auto show = [&](double lb) {
            const double v = unit == "kg" ? std::round(lb * kLbToKg * 2.0) / 2.0 : lb;
            return QString::number(v, 'g', 4);
        };
        const double lo = dumbbells.first().toDouble(), hi = dumbbells.last().toDouble();
        parts << (lo == hi ? QStringLiteral("DB %1 %2").arg(show(lo), unit)
                           : QStringLiteral("DB %1–%2 %3").arg(show(lo), show(hi), unit));
    }
    parts << other;
    return parts.isEmpty() ? QStringLiteral("Body weight only") : parts.join(", ");
}

QVariantList ProfileVM::summary() const {
    const QString goalId = m_draft.value("goal").toString();
    const Program* program = Programs::instance().find(goalId.toStdString());
    const QString unit = m_draft.value("units").toString();
    const QString bodyUnits = m_draft.value("bodyUnits").toString();
    const QString place = m_draft.value("place").toString();
    const QString kitWords = kitSummary(m_draft.value("dumbbells").toList(), m_draft.value("other").toStringList(), unit);

    QStringList limits;
    if (m_draft.value("care").toString() == "yes")
        for (const QVariant& v : m_draft.value("joints").toList()) {
            const QVariantMap j = v.toMap();
            limits << QStringLiteral("%1%2 · stage %3").arg(j.value("joint").toString(), sideWord(j.value("side").toString())).arg(j.value("stage").toInt());
        }

    const QString sport = m_draft.value("sport").toString();
    QString startTitle = QStringLiteral("Not answered");
    for (const Start& s : kStarts)
        if (m_draft.value("start").toString() == s.id) startTitle = QString::fromUtf8(s.title);
    const QString game = m_draft.value("game").toString();

    auto row = [](const char* step, const char* label, const QString& value) {
        return QVariantMap{{"step", step}, {"label", label}, {"value", value}};
    };
    return {
        row("goal", "Goal", program ? toQt(program->name) : QStringLiteral("Not picked")),
        row("days", "Days and units", daysText(m_draft.value("days").toList()) + " · " + unit
                + (bodyUnits.isEmpty() || bodyUnits == unit ? QString() : QStringLiteral(" · body weight in ") + bodyUnits)),
        row("places", "Places", place == "gym" ? QStringLiteral("Gym")
                                               : (place == "both" ? QStringLiteral("Home and gym · ") : QStringLiteral("Home · ")) + kitWords),
        row("body", "Joints that need care", limits.isEmpty() ? QStringLiteral("None") : limits.join(", ")),
        row("sport", "Sport", sport.isEmpty() ? QStringLiteral("None")
                                              : sportName(sport) + " · " + (m_draft.value("sportDays").toList().isEmpty()
                                                    ? QStringLiteral("not playing right now") : daysText(m_draft.value("sportDays").toList()))),
        row("start", "Last trained regularly", startTitle),
        row("game", "Game", game == "on" ? QStringLiteral("On") : game == "off" ? QStringLiteral("Off") : QStringLiteral("Not picked")),
    };
}

QStringList ProfileVM::notes() const {
    QStringList out;
    const QString sport = m_draft.value("sport").toString();
    if (!sport.isEmpty()) {
        // A training day right before a sport day keeps the legs light (ADR-030).
        const std::vector<int> days = sortedDays(m_draft.value("days").toList());
        const std::vector<int> sportDays = sortedDays(m_draft.value("sportDays").toList());
        QStringList near;
        for (int d : days)
            if (std::find(sportDays.begin(), sportDays.end(), (d + 1) % 7) != sportDays.end()) near << kWeekdays[d];
        if (!near.isEmpty())
            out << QStringLiteral("%1 %2 before %3: legs stay light then.")
                       .arg(near.join(", "), near.size() > 1 ? "are days" : "is the day", sportName(sport).toLower());
    }
    out << QStringLiteral("Each morning a 12-minute stretch waits on Today. Static holds only — never right before your sport.");
    return out;
}

void ProfileVM::applyDraft() {
    const QVariantMap d = m_draft;
    const Date today = m_c->today();
    m_c->change(QStringLiteral("Set up"), [&](Log& log) {
        Profile& p = log.profile;
        const QString goal = d.value("goal").toString();
        if (!goal.isEmpty()) p.goalProgram = goal.toStdString();
        unitFromString(d.value("units").toString().toStdString(), p.units);
        Unit scale = p.units;
        unitFromString(d.value("bodyUnits").toString().toStdString(), scale);
        if (scale == p.units) p.kv.erase("units.body");
        else p.kv["units.body"] = toString(scale);
        p.days = sortedDays(d.value("days").toList());

        // Places: the home kit is the one the user just checked. A gym keeps
        // the full-gym default (edit it in Settings → Places).
        const QString place = d.value("place").toString();
        const Profile fresh = defaultProfile();
        for (const char* key : {"home", "gym", "limited"})
            if (!p.equipment.count(key)) p.equipment[key] = fresh.equipment.at(key);
        if (place != "gym") {
            Kit kit;
            for (const QVariant& w : d.value("dumbbells").toList()) kit.dumbbells.push_back(w.toDouble());
            kit.other = toStd(d.value("other").toStringList());
            p.equipment["home"] = kit;
        }
        p.kv["places"] = place.toStdString();

        // Joints → Limitation records: update, add, or tombstone.
        const bool care = d.value("care").toString() == "yes";
        std::vector<Joint> kept;
        if (care) {
            for (const QVariant& v : d.value("joints").toList()) {
                const QVariantMap j = v.toMap();
                Limitation l;
                if (!jointFromString(j.value("joint").toString().toStdString(), l.joint)) continue;
                sideFromString(j.value("side").toString().toStdString(), l.side);
                l.stage = std::clamp(j.value("stage").toInt(), 1, 4);
                l.since = today;
                kept.push_back(l.joint);
                bool found = false;
                for (Limitation& old : log.limitations) {
                    if (old.deleted || old.joint != l.joint) continue;
                    found = true;
                    if (old.side != l.side || old.stage != l.stage) {
                        old.side = l.side;
                        old.stage = l.stage;
                        old = m_c->stamped(old);
                    }
                }
                if (!found) log.limitations.push_back(m_c->stamped(l));
            }
        }
        for (Limitation& old : log.limitations) {
            if (old.deleted || std::find(kept.begin(), kept.end(), old.joint) != kept.end()) continue;
            old.deleted = true;
            old = m_c->stamped(old);
        }

        p.sport = d.value("sport").toString().toStdString();
        p.sportDays = p.sport.empty() ? std::vector<int>{} : sortedDays(d.value("sportDays").toList());

        // Return ramp (P9): a break longer than a month starts lighter, from today.
        const std::string start = d.value("start").toString().toStdString();
        if (!start.empty()) {
            const bool changed = start != p.lastTrained;
            p.lastTrained = start;
            if (start == "month") p.rampStart = Date{};
            else if (changed || p.rampStart.year <= 1970) p.rampStart = today;
        }

        const QString game = d.value("game").toString();
        if (!game.isEmpty() && (game == "on") != gameOn(log)) {
            GameModeChange g;
            g.date = today;
            g.on = game == "on";
            log.gameModes.push_back(m_c->stamped(g));
        }

        p.onboarded = true;
        p.updatedAt = m_c->nowMs();
    });
}

// ---- words and choices ----------------------------------------------------------

QVariantList ProfileVM::goals() const {
    QVariantList out;
    // The order of the spec, not of the file names.
    for (const char* id : {"badminton", "lean-upper", "lean-lower", "general"})
        if (const Program* p = Programs::instance().find(id))
            out << QVariantMap{{"id", toQt(p->id)}, {"name", toQt(p->name)}, {"blurb", toQt(p->blurb)},
                               {"strength", p->count("strength")}, {"cardio", p->count("cardio")}};
    for (const Program& p : Programs::instance().all()) {
        const bool listed = std::any_of(out.begin(), out.end(), [&](const QVariant& v) { return v.toMap().value("id").toString() == toQt(p.id); });
        if (!listed)
            out << QVariantMap{{"id", toQt(p.id)}, {"name", toQt(p.name)}, {"blurb", toQt(p.blurb)},
                               {"strength", p.count("strength")}, {"cardio", p.count("cardio")}};
    }
    return out;
}

QVariantList ProfileVM::sports() const {
    QVariantList out;
    for (const SportName& s : kSports) out << QVariantMap{{"id", s.id}, {"name", s.name}};
    out << QVariantMap{{"id", ""}, {"name", "None"}};
    return out;
}

QVariantList ProfileVM::startChoices() const {
    QVariantList out;
    for (const Start& s : kStarts)
        out << QVariantMap{{"id", s.id}, {"title", QString::fromUtf8(s.title)}, {"subtitle", QString::fromUtf8(s.subtitle)}};
    return out;
}

QStringList ProfileVM::weekdays() const {
    QStringList out;
    for (const char* d : kWeekdays) out << d;
    return out;
}

QVariantList ProfileVM::dumbbellChoices() const {
    QVariantList out;
    for (int w = 5; w <= 50; w += 5) out << w;
    return out;
}

// A weight typed in the training unit → lb, to the nearest half pound
// (10 kg → 22 lb, which reads back as 10 kg). 0 = not a usable weight.
double ProfileVM::dumbbellLb(double weight, const QString& unit) const {
    const double lb = unit == "kg" ? weight / kLbToKg : weight;
    const double rounded = std::round(lb * 2.0) / 2.0;
    return rounded >= 1.0 && rounded <= 300.0 ? rounded : 0.0;
}

QStringList ProfileVM::otherItems() const {
    return {"Bands", "Mat", "Treadmill", "Bench", "Pull-up bar", "Box", "Kettlebell", "Barbell", "Cables", "Machines"};
}

QString ProfileVM::feelText(const QString& joint, int stage) const {
    stage = std::clamp(stage, 1, 4);
    return QString::fromUtf8(joint == "Knee" ? kKneeFeel[stage] : kFeel[stage]);
}

QString ProfileVM::stageUse(const QString& joint, int stage) const {
    stage = std::clamp(stage, 1, 4);
    if (joint == "Knee") return QString::fromUtf8(kKneeUse[stage]);
    const QString j = joint.toLower();
    switch (stage) {
    case 1: return QStringLiteral("Plans use: low %1 stress only.").arg(j);
    case 2: return QStringLiteral("Plans use: up to medium %1 stress.").arg(j);
    case 3: return QStringLiteral("Plans use: up to high %1 stress.").arg(j);
    default: return QStringLiteral("Plans use everything; impact only after a readiness gate.");
    }
}

QString ProfileVM::sportName(const QString& id) const {
    for (const SportName& s : kSports)
        if (id == s.id) return s.name;
    if (id.isEmpty()) return QStringLiteral("None");
    return id.left(1).toUpper() + id.mid(1);
}

QString ProfileVM::daysText(const QVariantList& days) const {
    QStringList out;
    for (int d : sortedDays(days)) out << kWeekdays[d];
    return out.isEmpty() ? QStringLiteral("No days") : out.join(" ");
}

// The questionnaire is linked, never copied (arc42 §8.9).
QString ProfileVM::parqUrl() const { return QStringLiteral("https://eparmedx.com/"); }

// ---- settings ----------------------------------------------------------------------

void ProfileVM::editProfile(const std::function<void(Profile&)>& edit) {
    m_c->changeQuietly([&](Log& log) {
        edit(log.profile);
        log.profile.updatedAt = m_c->nowMs();
    });
}

QVariantMap ProfileVM::profile() const {
    const Log& log = m_c->log();
    const Profile& p = log.profile;
    const Program& program = Programs::instance().of(log);
    const QString limits = toQt(body::summary(log, m_c->today()));
    const auto rest = p.kv.find("rest.seconds");
    return {
        {"goal", toQt(program.id)}, {"goalName", toQt(program.name)},
        {"days", intList(p.days)}, {"daysText", daysText(intList(p.days))},
        {"sport", toQt(p.sport)},
        {"sportText", p.sport.empty() ? QStringLiteral("None")
                                      : sportName(toQt(p.sport)) + " · " + (p.sportDays.empty() ? QStringLiteral("not playing right now")
                                                                                              : daysText(intList(p.sportDays)))},
        {"limitsText", limits.isEmpty() ? QStringLiteral("None set") : limits},
        {"lastTrained", toQt(p.lastTrained)},
        {"smallSpace", p.smallSpace}, {"quietOnly", p.quietOnly},
        {"restSeconds", rest == p.kv.end() ? 90 : QString::fromStdString(rest->second).toInt()},
        {"home", kitText("home")}, {"gym", kitText("gym")}, {"limited", kitText("limited")},
    };
}

void ProfileVM::setGoal(const QString& programId) {
    if (!Programs::instance().find(programId.toStdString())) return;
    editProfile([&](Profile& p) { p.goalProgram = programId.toStdString(); });
}

void ProfileVM::setDays(const QVariantList& days) {
    editProfile([&](Profile& p) { p.days = sortedDays(days); });
}

void ProfileVM::setRestSeconds(int seconds) {
    seconds = std::clamp(seconds, 15, 600);
    editProfile([&](Profile& p) { p.kv["rest.seconds"] = std::to_string(seconds); });
}

QVariantMap ProfileVM::kit(const QString& place) const {
    const auto& eq = m_c->log().profile.equipment;
    const auto it = eq.find(place.toStdString());
    QVariantList dumbbells;
    QStringList other;
    if (it != eq.end()) {
        for (double w : it->second.dumbbells) dumbbells << w;
        other = toQt(it->second.other);
    }
    return {{"dumbbells", dumbbells}, {"other", other}};
}

QString ProfileVM::kitText(const QString& place) const {
    const QVariantMap k = kit(place);
    return kitSummary(k.value("dumbbells").toList(), k.value("other").toStringList(),
                      QString(toString(m_c->log().profile.units)));
}

void ProfileVM::toggleDumbbell(const QString& place, double lb) {
    editProfile([&](Profile& p) {
        std::vector<double>& v = p.equipment[place.toStdString()].dumbbells;
        const auto it = std::find(v.begin(), v.end(), lb);
        if (it != v.end()) v.erase(it);
        else v.push_back(lb);
        std::sort(v.begin(), v.end());
    });
}

bool ProfileVM::addDumbbell(const QString& place, double lb) {
    if (lb <= 0) return false;
    const auto& eq = m_c->log().profile.equipment;
    const auto it = eq.find(place.toStdString());
    if (it != eq.end() && std::find(it->second.dumbbells.begin(), it->second.dumbbells.end(), lb) != it->second.dumbbells.end()) return false;
    toggleDumbbell(place, lb);
    return true;
}

void ProfileVM::toggleOther(const QString& place, const QString& item) {
    editProfile([&](Profile& p) {
        std::vector<std::string>& v = p.equipment[place.toStdString()].other;
        const auto it = std::find(v.begin(), v.end(), item.toStdString());
        if (it != v.end()) v.erase(it);
        else v.push_back(item.toStdString());
    });
}

void ProfileVM::setSmallSpace(bool on) {
    editProfile([&](Profile& p) { p.smallSpace = on; });
}

void ProfileVM::setQuietOnly(bool on) {
    editProfile([&](Profile& p) { p.quietOnly = on; });
}
