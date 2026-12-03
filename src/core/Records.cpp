#include "core/Records.h"

namespace ironlog {

namespace {
const char* const kJoints[] = {"Knee", "Shoulder", "Lower back", "Ankle", "Hip", "Wrist", "Neck"};
const char* const kSides[] = {"Left", "Right", "Both"};
const char* const kSkills[] = {"Arms", "Shoulders", "Chest", "Back", "Core", "Legs", "Stamina", "Mobility"};
const char* const kPainKinds[] = {"session", "flare-up", "next morning", "weekly rating", "red flag cleared"};

template <typename E, std::size_t N>
bool lookup(const char* const (&names)[N], const std::string& s, E& out) {
    for (std::size_t i = 0; i < N; ++i)
        if (s == names[i]) { out = static_cast<E>(i); return true; }
    return false;
}
} // namespace

const char* toString(Joint j) { return kJoints[static_cast<int>(j)]; }
const char* toString(Side s) { return kSides[static_cast<int>(s)]; }
const char* toString(Skill s) { return kSkills[static_cast<int>(s)]; }
const char* toString(Unit u) { return u == Unit::Kg ? "kg" : "lb"; }
const char* toString(PainKind k) { return kPainKinds[static_cast<int>(k)]; }

bool jointFromString(const std::string& s, Joint& out) { return lookup(kJoints, s, out); }
bool sideFromString(const std::string& s, Side& out) { return lookup(kSides, s, out); }
bool skillFromString(const std::string& s, Skill& out) { return lookup(kSkills, s, out); }
bool painKindFromString(const std::string& s, PainKind& out) { return lookup(kPainKinds, s, out); }
bool unitFromString(const std::string& s, Unit& out) {
    if (s == "kg") { out = Unit::Kg; return true; }
    if (s == "lb") { out = Unit::Lb; return true; }
    return false;
}

bool gameOn(const Log& log) {
    const GameModeChange* last = nullptr;
    for (const GameModeChange& g : log.gameModes) {
        if (g.deleted) continue;
        if (!last || g.date > last->date || (g.date == last->date && g.updatedAt >= last->updatedAt))
            last = &g;
    }
    return last ? last->on : true;
}

} // namespace ironlog
