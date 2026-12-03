#include "core/Body.h"

#include <algorithm>
#include <cctype>

namespace ironlog::body {

namespace {

std::size_t idx(Joint j) { return static_cast<std::size_t>(j); }

std::string lowerName(Joint j) {
    std::string s = toString(j);
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

// Live reports, oldest first (by day, then time, then updatedAt).
std::vector<const PainReport*> sorted(const Log& log) {
    std::vector<const PainReport*> v;
    for (const PainReport& p : log.pain)
        if (!p.deleted) v.push_back(&p);
    std::stable_sort(v.begin(), v.end(), [](const PainReport* a, const PainReport* b) {
        if (a->date != b->date) return a->date < b->date;
        if (a->minute != b->minute) return a->minute < b->minute;
        return a->updatedAt < b->updatedAt;
    });
    return v;
}

bool isOrigin(const PainReport& p) {
    return p.kind == PainKind::Session || p.kind == PainKind::FlareUp;
}

// The session / flare-up report a next-morning answer belongs to.
const PainReport* originOf(const std::vector<const PainReport*>& all, std::size_t morningIndex) {
    const PainReport& m = *all[morningIndex];
    for (std::size_t i = morningIndex; i-- > 0;) {
        const PainReport& p = *all[i];
        if (!isOrigin(p) || p.joint != m.joint) continue;
        if (m.date.toDayNumber() - p.date.toDayNumber() > 3) return nullptr;
        return &p;
    }
    return nullptr;
}

} // namespace

PainAction painAction(int during, std::optional<int> nextMorning) {
    if (during > 5) return PainAction::Drop;
    if (nextMorning && (*nextMorning > 5 || *nextMorning > during)) return PainAction::Drop;
    if (during >= 4 || (nextMorning && *nextMorning >= 4)) return PainAction::Hold;
    return PainAction::Keep;
}

bool State::isDropped(const std::string& exerciseId) const {
    return std::any_of(dropped.begin(), dropped.end(),
                       [&](const DroppedExercise& d) { return d.exerciseId == exerciseId; });
}

bool State::anyLimited() const {
    return std::any_of(joints.begin(), joints.end(),
                       [](const JointState& j) { return j.limited || j.redFlag; });
}

const Limitation* limitationOf(const Log& log, Joint j) {
    const Limitation* best = nullptr;
    for (const Limitation& l : log.limitations) {
        if (l.deleted || l.joint != j) continue;
        if (!best || l.updatedAt >= best->updatedAt) best = &l;
    }
    return best;
}

State currentState(const Log& log, Date today) {
    State s;
    for (int j = 0; j < kJointCount; ++j) {
        if (const Limitation* l = limitationOf(log, static_cast<Joint>(j))) {
            JointState& js = s.joints[static_cast<std::size_t>(j)];
            js.limited = true;
            js.side = l->side;
            js.baseStage = js.stage = std::clamp(l->stage, 1, kMaxStage);
        }
    }

    const auto all = sorted(log);
    const long now = today.toDayNumber();
    std::array<bool, kJointCount> jointDrop{};
    std::array<Date, kJointCount> jointDropUntil{};

    for (std::size_t i = 0; i < all.size(); ++i) {
        const PainReport& p = *all[i];
        if (p.date > today) continue;
        JointState& js = s.joints[idx(p.joint)];
        const long age = now - p.date.toDayNumber();

        // Red flags stay until a later "cleared by a professional".
        if (p.kind == PainKind::RedFlagCleared) { js.redFlag = false; continue; }
        if (!p.flags.empty()) js.redFlag = true;
        if (p.kind == PainKind::WeeklyRating) continue;

        // Which action does this report lead to, and on what?
        PainAction action = PainAction::Keep;
        const PainReport* origin = &p;
        if (p.kind == PainKind::NextMorning) {
            origin = originOf(all, i);
            if (!origin) continue;
            action = painAction(origin->level, p.level);
        } else {
            action = painAction(p.level);
        }

        const bool onExercise = origin->kind == PainKind::Session && !origin->exerciseId.empty();
        if (action == PainAction::Drop && age < kDropDays) {
            const Date until = p.date.addDays(kDropDays);
            if (onExercise) {
                if (!s.isDropped(origin->exerciseId))
                    s.dropped.push_back({origin->exerciseId, until, p.joint});
            } else {
                jointDrop[idx(p.joint)] = true;
                jointDropUntil[idx(p.joint)] = until;
            }
        } else if (action != PainAction::Keep && age < kHoldDays) {
            js.hold = true;
        }
    }

    for (std::size_t j = 0; j < kJointCount; ++j) {
        if (!jointDrop[j]) continue;
        JointState& js = s.joints[j];
        // No limitation yet → the flare-up makes one at stage 1.
        if (!js.limited) { js.limited = true; js.baseStage = 2; }
        js.stage = std::max(1, js.baseStage - 1);
        js.dropUntil = jointDropUntil[j];
        js.hold = true;
    }
    return s;
}

std::string Fit::reason() const {
    if (painDrop) return "pain last time";
    std::string r = "your " + lowerName(joint);
    if (redFlag) r += " (red flag)";
    return r;
}

Fit fits(const Exercise& e, const State& s) {
    Fit f;
    for (int j = 0; j < kJointCount; ++j) {
        const Joint joint = static_cast<Joint>(j);
        const JointState& js = s.at(joint);
        const int stress = e.stressOn(joint);
        if (js.redFlag && stress > 0) return {false, joint, true, false};
        if (!js.limited) continue;
        if (stress > maxStress(js.stage)) return {false, joint, false, false};
        // Impact (jumps, running) waits for stage 4 on a weight-bearing joint.
        const bool weightBearing = joint == Joint::Knee || joint == Joint::Ankle
                                || joint == Joint::Hip || joint == Joint::LowerBack;
        if (e.impact && weightBearing && js.stage < kMaxStage) return {false, joint, false, false};
        if (e.overhead && joint == Joint::Shoulder && js.stage < 3) return {false, joint, false, false};
        if (e.deepBend && joint == Joint::Knee && js.stage < 3) return {false, joint, false, false};
    }
    for (const DroppedExercise& d : s.dropped)
        if (d.exerciseId == e.id) return {false, d.joint, false, true};
    return f;
}

std::optional<PainReport> pendingMorningCheck(const Log& log, Date today) {
    const auto all = sorted(log);
    for (std::size_t i = all.size(); i-- > 0;) {
        const PainReport& p = *all[i];
        if (!isOrigin(p) || p.level < 1) continue;
        if (p.date >= today) continue;                       // asked the NEXT morning
        if (today.toDayNumber() - p.date.toDayNumber() > 3) break;
        bool answered = false;
        for (std::size_t k = i + 1; k < all.size(); ++k) {
            const PainReport& q = *all[k];
            if (q.joint != p.joint) continue;
            if (q.kind == PainKind::NextMorning || isOrigin(q)) { answered = q.kind == PainKind::NextMorning; break; }
        }
        if (!answered) return p;
        return std::nullopt;                                  // only the latest matters
    }
    return std::nullopt;
}

std::vector<Pin> pins(const Log& log, Date today) {
    std::vector<Pin> out;
    const auto all = sorted(log);
    const State st = currentState(log, today);
    for (int j = 0; j < kJointCount; ++j) {
        const Joint joint = static_cast<Joint>(j);
        const PainReport* last = nullptr;
        for (const PainReport* p : all)
            if (p->joint == joint && p->kind != PainKind::RedFlagCleared && p->date <= today) last = p;
        if (!last) continue;
        const bool recent = today.toDayNumber() - last->date.toDayNumber() < kPinDays;
        const bool flagged = st.at(joint).redFlag;
        if (flagged || (recent && last->level >= 3))
            out.push_back({joint, last->side, last->level, flagged});
    }
    return out;
}

std::vector<PainReport> painLog(const Log& log, Joint j) {
    std::vector<PainReport> out;
    for (const PainReport* p : sorted(log))
        if (p->joint == j) out.push_back(*p);
    return out;
}

std::string summary(const Log& log, Date today) {
    const State st = currentState(log, today);
    std::string out;
    for (int j = 0; j < kJointCount; ++j) {
        const JointState& js = st.joints[static_cast<std::size_t>(j)];
        if (!js.limited && !js.redFlag) continue;
        if (!out.empty()) out += ", ";
        out += toString(static_cast<Joint>(j));
        if (js.side != Side::Both) out += std::string(" (") + (js.side == Side::Left ? "left" : "right") + ")";
        out += js.redFlag ? " · red flag" : " · stage " + std::to_string(js.stage);
    }
    return out;
}

} // namespace ironlog::body
