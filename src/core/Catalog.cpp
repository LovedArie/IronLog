#include "core/Catalog.h"

#include <algorithm>
#include <cctype>

namespace ironlog {

namespace {

struct MuscleInfo {
    const char* key;
    const char* name;
    Skill skill;
};
const MuscleInfo kMuscles[] = {
    {"chest", "Chest", Skill::Chest},
    {"frontDelt", "Front shoulders", Skill::Shoulders},
    {"rearDelt", "Rear shoulders", Skill::Shoulders},
    {"biceps", "Biceps", Skill::Arms},
    {"triceps", "Triceps", Skill::Arms},
    {"forearms", "Forearms", Skill::Arms},
    {"abs", "Abs", Skill::Core},
    {"obliques", "Obliques", Skill::Core},
    {"hipFlexors", "Hip flexors", Skill::Legs},
    {"quads", "Quads", Skill::Legs},
    {"hamstrings", "Hamstrings", Skill::Legs},
    {"glutes", "Glutes", Skill::Legs},
    {"calves", "Calves", Skill::Legs},
    {"lats", "Lats", Skill::Back},
    {"upperBack", "Upper back", Skill::Back},
    {"lowerBack", "Lower back", Skill::Back},
};

std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

template <typename T>
const T* findIn(const std::vector<T>& v, const std::string& id) {
    for (const T& x : v)
        if (x.id == id) return &x;
    return nullptr;
}

} // namespace

const Exercise* Catalog::exercise(const std::string& id) const { return findIn(exercises, id); }
const Stretch* Catalog::stretch(const std::string& id) const { return findIn(stretches, id); }
const Routine* Catalog::routine(const std::string& id) const { return findIn(routines, id); }

const Exercise* Catalog::exerciseByName(const std::string& name) const {
    const std::string want = lower(name);
    for (const Exercise& e : exercises)
        if (lower(e.name) == want) return &e;
    return nullptr;
}

std::string Catalog::exerciseName(const std::string& id) const {
    const Exercise* e = exercise(id);
    return e ? e->name : id;
}

std::string muscleName(const std::string& key) {
    for (const MuscleInfo& m : kMuscles)
        if (key == m.key) return m.name;
    return key;
}

Skill skillOfMuscle(const std::string& key) {
    for (const MuscleInfo& m : kMuscles)
        if (key == m.key) return m.skill;
    return Skill::Core;
}

const std::vector<std::string>& allMuscleKeys() {
    static const std::vector<std::string> keys = [] {
        std::vector<std::string> k;
        for (const MuscleInfo& m : kMuscles) k.emplace_back(m.key);
        return k;
    }();
    return keys;
}

std::vector<Joint> jointsOfSkill(Skill s) {
    switch (s) {
    case Skill::Legs: return {Joint::Knee, Joint::Hip, Joint::Ankle};
    case Skill::Shoulders: return {Joint::Shoulder};
    case Skill::Arms: return {Joint::Wrist, Joint::Shoulder};
    case Skill::Back: return {Joint::LowerBack, Joint::Neck};
    case Skill::Core: return {Joint::LowerBack};
    default: return {};
    }
}

Skill skillOfJoint(Joint j) {
    switch (j) {
    case Joint::Knee: case Joint::Hip: case Joint::Ankle: return Skill::Legs;
    case Joint::Shoulder: return Skill::Shoulders;
    case Joint::Wrist: return Skill::Arms;
    case Joint::LowerBack: case Joint::Neck: return Skill::Back;
    }
    return Skill::Legs;
}

} // namespace ironlog
