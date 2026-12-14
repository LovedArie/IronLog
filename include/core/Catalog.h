#pragma once
// Catalog.h — what exists: exercises, stretches, routines (arc42 §5.2, F2).
// The content comes from data/exercises.json and data/stretches.json; the
// services layer reads the files and fills these structs. Pure C++.

#include <array>
#include <string>
#include <vector>

#include "core/Records.h"

namespace ironlog {

// One point of an exercise's form check: a body part, how it should be, and
// the mistake to avoid. x,y: where it is on the how-to picture (0..1), or -1.
struct FormPoint {
    std::string part;                // "Back", "Stance", "Feet", "Tighten"…
    std::string text;
    std::string avoid;               // "" when there is no usual mistake
    double x = -1.0, y = -1.0;
    double xWoman = -1.0, yWoman = -1.0;   // on the woman's picture, while its pose differs; else = x, y
};

// A sensation that means something is off, and what to change.
struct FeelWarning {
    std::string what;                // "Tension in the neck"
    std::string fix;                 // what it means and what to do
};

struct Exercise {
    std::string id;                  // stable slug: "boxsquat"
    std::string name;                // "Box squat"
    std::string kind = "reps";       // reps | hold
    std::string pattern;             // squat | hinge | lunge | push | pull | core | mobility | cardio | warmup | prehab
    bool compound = false;           // multi-joint
    Skill skill = Skill::Legs;       // the skill it trains most
    std::vector<std::string> mainMuscles;     // display keys: "quads", "glutes"…
    std::vector<std::string> helperMuscles;
    // Needed equipment: ALL groups must be met; a group is met by ANY of its
    // items. {{"Dumbbells"}, {"Box", "Bench"}} = dumbbells and (a box or a bench).
    std::vector<std::vector<std::string>> equipment;
    std::array<int, kJointCount> stress{};    // per joint: 0 none · 1 low · 2 medium · 3 high
    bool kneeling = false, impact = false, deepBend = false, overhead = false;
    bool quiet = true;               // OK in a flat at night (no jumping, no dropping)
    int sets = 3;
    int repsLow = 8, repsHigh = 12;  // double progression range (P4)
    int seconds = 0;                 // holds: target seconds
    double startWeightLb = 0.0;      // first-ever suggestion; 0 = bodyweight
    std::vector<std::string> cues;   // 3 form tips
    std::vector<FormPoint> form;     // form check: back, stance, feet, what to tighten…
    std::vector<std::string> feel;   // what a good rep feels like, and where
    std::vector<FeelWarning> notFeel;   // sensations that mean something is off
    std::vector<std::string> alts;   // closest variants, best first (swaps)
    std::string why;                 // one line: why it's in a plan
    // Score inputs 0..3 (ADR-031): how well it builds, how well it carries to sport.
    int effectiveness = 2;
    int sportTransfer = 1;
    bool hasPicture = false;         // how-to picture + clip exist
    bool hasDiagram = false;         // muscle diagram exists

    int stressOn(Joint j) const { return stress[static_cast<std::size_t>(j)]; }
};

struct Stretch {
    std::string id;
    std::string name;
    std::string area;                // "Shoulders", "Hip flexors"… (body coverage, P8)
    std::string how;                 // one or two sentences
    std::vector<std::string> sides;  // {"Right side","Left side"} or {"Hold"}; empty when reps
    std::string reps;                // "8–10 slow rounds"; "" when timed
    bool tight = false;              // a marked tight spot (grows with +15 s)
    bool kneeling = false;
    std::string picture;             // file key, "" = none: "stretch-neck", "catcow"
};

struct Routine {
    std::string id;                  // morning | addons
    std::string title;
    std::vector<std::string> stretchIds;
    int defaultHold = 30;            // seconds per side
};

class Catalog {
public:
    std::vector<Exercise> exercises;
    std::vector<Stretch> stretches;
    std::vector<Routine> routines;

    const Exercise* exercise(const std::string& id) const;
    const Exercise* exerciseByName(const std::string& name) const;   // case-insensitive
    const Stretch* stretch(const std::string& id) const;
    const Routine* routine(const std::string& id) const;
    // Name for an id, or the id itself when the exercise is unknown.
    std::string exerciseName(const std::string& id) const;
};

// The three muscle vocabularies (arc42 §8.16): display key → words and skill.
// "frontDelt" → "Front shoulders" → Skill::Shoulders.
std::string muscleName(const std::string& key);
Skill skillOfMuscle(const std::string& key);
const std::vector<std::string>& allMuscleKeys();          // the 16 display keys
// Joints that belong to a skill's detail (arc42 §8.6.1).
std::vector<Joint> jointsOfSkill(Skill s);
Skill skillOfJoint(Joint j);

} // namespace ironlog
