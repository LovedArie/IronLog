#include "vm/BodyVM.h"

#include <algorithm>

#include "services/Ladders.h"
#include "services/QtConvert.h"

using namespace ironlog;

namespace {

bool parseJoint(const QString& name, Joint& out) { return jointFromString(toStd(name), out); }

QString lower(Joint j) { return QString::fromUtf8(toString(j)).toLower(); }

int sideIndex(Side s) { return s == Side::Left ? 0 : s == Side::Right ? 1 : 2; }

std::vector<std::string> toFlags(const QStringList& flags) {
    std::vector<std::string> out;
    for (const QString& f : flags) out.push_back(toStd(f));
    return out;
}

} // namespace

BodyVM::BodyVM(QObject* parent) : QObject(parent), m_c(Controller::instance()) { Q_ASSERT(m_c); }

BodyVM* BodyVM::create(QQmlEngine*, QJSEngine*) { return new BodyVM; }

// ---- limitations -------------------------------------------------------------

QVariantList BodyVM::limitations() const {
    const Log& log = m_c->log();
    const body::State st = body::currentState(log, m_c->today());
    QVariantList out;
    for (int j = 0; j < kJointCount; ++j) {
        const Joint joint = static_cast<Joint>(j);
        const Limitation* l = body::limitationOf(log, joint);
        if (!l) continue;
        const body::JointState& js = st.at(joint);
        const bool lowered = js.stage < js.baseStage;
        const int daysLeft = lowered ? static_cast<int>(js.dropUntil.toDayNumber() - m_c->today().toDayNumber()) : 0;
        QString loweredText;
        if (lowered)
            loweredText = QStringLiteral("Lowered from stage %1 to %2 after a flare-up, for %3 more day%4.")
                              .arg(js.baseStage).arg(js.stage).arg(std::max(1, daysLeft)).arg(daysLeft == 1 ? "" : "s");
        else if (js.hold)
            loweredText = QStringLiteral("On hold this week: no increases for your %1.").arg(lower(joint));
        out << QVariantMap{
            {"joint", toString(joint)}, {"side", toString(l->side)}, {"sideIndex", sideIndex(l->side)},
            {"stage", js.baseStage}, {"stageNow", js.stage},
            {"ladder", Ladders::instance().text(joint, js.stage)},
            {"unlocks", Ladders::instance().unlocks(joint, js.stage)},
            {"lowered", lowered}, {"loweredText", loweredText}, {"hold", js.hold}, {"redFlag", js.redFlag},
        };
    }
    return out;
}

QStringList BodyVM::redFlags() const {
    const body::State st = body::currentState(m_c->log(), m_c->today());
    QStringList out;
    for (int j = 0; j < kJointCount; ++j)
        if (st.joints[static_cast<std::size_t>(j)].redFlag) out << toString(static_cast<Joint>(j));
    return out;
}

QStringList BodyVM::freeJoints() const {
    QStringList out;
    for (int j = 0; j < kJointCount; ++j)
        if (!body::limitationOf(m_c->log(), static_cast<Joint>(j))) out << toString(static_cast<Joint>(j));
    return out;
}

QString BodyVM::ladderText(const QString& joint, int stage) const {
    Joint j;
    return parseJoint(joint, j) ? Ladders::instance().text(j, stage) : QString();
}

QString BodyVM::summary() const { return toQt(body::summary(m_c->log(), m_c->today())); }

QVariantMap BodyVM::state(const QString& joint) const {
    Joint j;
    if (!parseJoint(joint, j)) return {};
    const body::JointState js = body::currentState(m_c->log(), m_c->today()).at(j);
    return {{"limited", js.limited}, {"side", toString(js.side)}, {"stage", js.stage}, {"baseStage", js.baseStage},
            {"redFlag", js.redFlag}, {"hold", js.hold}, {"lowered", js.stage < js.baseStage}};
}

void BodyVM::addLimitationIfNone(Log& log, Joint joint, Side side) const {
    if (body::limitationOf(log, joint)) return;
    Limitation l;
    l.joint = joint; l.side = side; l.stage = 1; l.since = m_c->today();
    log.limitations.push_back(m_c->stamped(l));
}

Side BodyVM::sideFor(Joint joint) const {
    const Limitation* l = body::limitationOf(m_c->log(), joint);
    return l ? l->side : Side::Both;
}

void BodyVM::add(const QString& joint) {
    Joint j;
    if (!parseJoint(joint, j) || body::limitationOf(m_c->log(), j)) return;
    m_c->change(QStringLiteral("Add limitation"), [&](Log& log) { addLimitationIfNone(log, j, Side::Both); });
}

void BodyVM::setStage(const QString& joint, int stage) {
    Joint j;
    if (!parseJoint(joint, j)) return;
    const Limitation* l = body::limitationOf(m_c->log(), j);
    const int to = std::clamp(stage, 1, body::kMaxStage);
    if (!l || l->stage == to) return;
    const Id id = l->id;
    m_c->change(QStringLiteral("Change stage"), [&](Log& log) {
        if (Limitation* x = findById(log.limitations, id)) { x->stage = to; x->updatedAt = m_c->nowMs(); }
    });
}

void BodyVM::setSide(const QString& joint, const QString& side) {
    Joint j;
    Side s;
    if (!parseJoint(joint, j) || !sideFromString(toStd(side), s)) return;
    const Limitation* l = body::limitationOf(m_c->log(), j);
    if (!l || l->side == s) return;
    const Id id = l->id;
    m_c->change(QStringLiteral("Change side"), [&](Log& log) {
        if (Limitation* x = findById(log.limitations, id)) { x->side = s; x->updatedAt = m_c->nowMs(); }
    });
}

void BodyVM::remove(const QString& joint) {
    Joint j;
    if (!parseJoint(joint, j) || !body::limitationOf(m_c->log(), j)) return;
    m_c->change(QStringLiteral("Remove limitation"), [&](Log& log) {
        for (Limitation& l : log.limitations)
            if (!l.deleted && l.joint == j) { l.deleted = true; l.updatedAt = m_c->nowMs(); }
    });
}

void BodyVM::clearRedFlag(const QString& joint) {
    Joint j;
    if (!parseJoint(joint, j)) return;
    PainReport p;
    p.date = m_c->today(); p.minute = m_c->minuteNow();
    p.kind = PainKind::RedFlagCleared; p.joint = j; p.side = sideFor(j);
    p = m_c->stamped(p);
    m_c->change(QStringLiteral("Red flag cleared"), [&](Log& log) { log.pain.push_back(p); });
}

// ---- pain --------------------------------------------------------------------

QStringList BodyVM::flags() const {
    return {"Swelling", "Heat or redness", "Locking", "Giving way", "Can't take weight"};
}

QString BodyVM::jointOf(const QString& exerciseId) const {
    const Exercise* e = m_c->catalog().exercise(toStd(exerciseId));
    if (!e) return {};
    // Highest stress wins; a joint the user already watches wins a tie.
    int best = -1, bestScore = 0;
    for (int j = 0; j < kJointCount; ++j) {
        const Joint joint = static_cast<Joint>(j);
        const int score = e->stressOn(joint) * 2 + (body::limitationOf(m_c->log(), joint) ? 1 : 0);
        if (e->stressOn(joint) > 0 && score > bestScore) { best = j; bestScore = score; }
    }
    return best < 0 ? QString() : QString::fromUtf8(toString(static_cast<Joint>(best)));
}

QVariantMap BodyVM::painVerdict(int level, bool flagged) const {
    if (flagged)
        return {{"warn", true},
                {"text", "<b>Stop this exercise.</b> A red flag means: please see a doctor or physio before "
                         "training it again. It stays out of your plans until you say it's cleared."}};
    if (level < 0) return {{"warn", false}, {"text", ""}};
    QString text;
    switch (body::painAction(level)) {
    case body::PainAction::Keep: text = "OK. Keep it; we'll ask again tomorrow morning."; break;
    case body::PainAction::Hold: text = "Hold. Same load next time, no increase. We'll ask again tomorrow morning."; break;
    case body::PainAction::Drop: text = "Too much. It leaves your plans for 2 weeks; the easier version comes back."; break;
    }
    return {{"warn", false}, {"text", QStringLiteral("%1/10: %2").arg(level).arg(text)}};
}

QVariantMap BodyVM::flareVerdict(const QString& joint, int level, bool flagged) const {
    Joint j;
    if (!parseJoint(joint, j)) return {{"warn", false}, {"text", ""}};
    const QString name = lower(j);
    if (flagged)
        return {{"warn", true},
                {"text", QStringLiteral("<b>Stop exercises that load your %1.</b> A red flag means: please see a "
                                        "doctor or physio. Plans leave them out until you say it's cleared.").arg(name)}};
    if (level < 0) return {{"warn", false}, {"text", ""}};
    QString text;
    switch (body::painAction(level)) {
    case body::PainAction::Keep: text = "Noted. Plans stay the same."; break;
    case body::PainAction::Hold: text = QStringLiteral("Hold: no increases for your %1 this week.").arg(name); break;
    case body::PainAction::Drop: {
        const Limitation* l = body::limitationOf(m_c->log(), j);
        if (!l) text = QStringLiteral("%1 is added as a limitation at stage 1 for now.").arg(toString(j));
        else if (l->stage > 1)
            text = QStringLiteral("Your %1 drops from stage %2 to %3 for 2 weeks.").arg(name).arg(l->stage).arg(l->stage - 1);
        else text = QStringLiteral("Your %1 stays at stage 1, the lowest; plans keep only low %1 stress.").arg(name);
        break;
    }
    }
    return {{"warn", false}, {"text", QStringLiteral("%1/10: %2 We'll ask again tomorrow morning.").arg(level).arg(text)}};
}

void BodyVM::reportSessionPain(const QString& exerciseId, const QString& joint, int level, const QStringList& flags) {
    Joint j;
    if (!parseJoint(joint, j)) return;
    PainReport p;
    p.date = m_c->today(); p.minute = m_c->minuteNow();
    p.kind = PainKind::Session; p.joint = j; p.side = sideFor(j);
    p.level = std::clamp(level, 0, 10);
    p.exerciseId = toStd(exerciseId);
    p.flags = toFlags(flags);
    p = m_c->stamped(p);
    m_c->change(QStringLiteral("Pain report"), [&](Log& log) { log.pain.push_back(p); });
}

void BodyVM::reportFlare(const QString& joint, const QString& side, int level, const QStringList& flags) {
    Joint j;
    if (!parseJoint(joint, j)) return;
    Side s = Side::Both;
    sideFromString(toStd(side), s);
    PainReport p;
    p.date = m_c->today(); p.minute = m_c->minuteNow();
    p.kind = PainKind::FlareUp; p.joint = j; p.side = s;
    p.level = std::clamp(level, 0, 10);
    p.flags = toFlags(flags);
    p = m_c->stamped(p);
    m_c->change(QStringLiteral("Flare-up"), [&](Log& log) {
        log.pain.push_back(p);
        // Too much, and the app didn't know this joint: it does now.
        if (body::painAction(p.level) == body::PainAction::Drop) addLimitationIfNone(log, j, s);
    });
}

void BodyVM::rateWeek(const QString& joint, int level) {
    Joint j;
    if (!parseJoint(joint, j)) return;
    PainReport p;
    p.date = m_c->today(); p.minute = m_c->minuteNow();
    p.kind = PainKind::WeeklyRating; p.joint = j; p.side = sideFor(j);
    p.level = std::clamp(level, 0, 10);
    p = m_c->stamped(p);
    m_c->change(QStringLiteral("Weekly rating"), [&](Log& log) { log.pain.push_back(p); });
}

QVariantList BodyVM::painLog(const QString& joint) const {
    Joint j;
    QVariantList out;
    if (!parseJoint(joint, j)) return out;
    for (const PainReport& p : body::painLog(m_c->log(), j)) {
        QStringList flags;
        for (const std::string& f : p.flags) flags << toQt(f);
        out << QVariantMap{
            {"date", isoOf(p.date)}, {"label", dayMonthLabel(p.date)}, {"kind", toString(p.kind)}, {"level", p.level},
            {"exercise", p.exerciseId.empty() ? QString() : toQt(m_c->catalog().exerciseName(p.exerciseId))},
            {"flags", flags},
        };
    }
    return out;
}

QVariantList BodyVM::pins() const {
    QVariantList out;
    for (const body::Pin& p : body::pins(m_c->log(), m_c->today()))
        out << QVariantMap{{"joint", toString(p.joint)}, {"side", toString(p.side)}, {"level", p.level}, {"flagged", p.flagged}};
    return out;
}

// ---- the next-morning question -------------------------------------------------

QVariantMap BodyVM::pendingMorningCheck() const {
    const auto p = body::pendingMorningCheck(m_c->log(), m_c->today());
    if (!p) return {};
    const int days = static_cast<int>(m_c->today().toDayNumber() - p->date.toDayNumber());
    const QString when = days == 1 ? QStringLiteral("yesterday") : QStringLiteral("%1 days ago").arg(days);
    QString text;
    if (p->kind == PainKind::Session && !p->exerciseId.empty())
        text = QStringLiteral("After %1 %2 (%3/10 during).")
                   .arg(toQt(m_c->catalog().exerciseName(p->exerciseId)).toLower(), when).arg(p->level);
    else if (p->kind == PainKind::Session)
        text = QStringLiteral("After your session %1 (%2/10 during).").arg(when).arg(p->level);
    else
        text = QStringLiteral("Your %1 flared up %2 (%3/10).").arg(lower(p->joint), when).arg(p->level);
    return {{"joint", toString(p->joint)}, {"jointLower", lower(p->joint)}, {"level", p->level},
            {"title", QStringLiteral("How's your %1 this morning?").arg(lower(p->joint))}, {"text", text}};
}

QString BodyVM::answerMorning(int level) {
    const auto origin = body::pendingMorningCheck(m_c->log(), m_c->today());
    if (!origin) return {};
    const int answer = std::clamp(level, 0, 10);
    const Joint j = origin->joint;
    const bool onExercise = origin->kind == PainKind::Session && !origin->exerciseId.empty();
    const body::PainAction action = body::painAction(origin->level, answer);

    QString outcome;
    switch (action) {
    case body::PainAction::Keep:
        outcome = QStringLiteral("%1/10: settled. Plans stay as they are.").arg(answer);
        break;
    case body::PainAction::Hold:
        outcome = QStringLiteral("%1/10: hold. No increases for your %2 this week.").arg(answer).arg(lower(j));
        break;
    case body::PainAction::Drop:
        if (onExercise)
            outcome = QStringLiteral("%1/10: %2 leaves your plans for 2 weeks; an easier version comes back.")
                          .arg(answer).arg(toQt(m_c->catalog().exerciseName(origin->exerciseId)));
        else
            outcome = QStringLiteral("%1/10: your %2 goes down a stage for 2 weeks.").arg(answer).arg(lower(j));
        break;
    }

    PainReport p;
    p.date = m_c->today(); p.minute = m_c->minuteNow();
    p.kind = PainKind::NextMorning; p.joint = j; p.side = origin->side; p.level = answer;
    p = m_c->stamped(p);
    const Side side = origin->side;
    m_c->change(QStringLiteral("Morning check"), [&](Log& log) {
        log.pain.push_back(p);
        if (action == body::PainAction::Drop && !onExercise) addLimitationIfNone(log, j, side);
    });
    return outcome;
}
