#pragma once
// Ladders.h — the stage ladder of each joint (data/ladders/*.json, F25):
// what each stage allows, in words, and what unlocks the next one.

#include <QString>
#include <array>

#include "core/Records.h"

namespace ironlog {

class Ladders {
public:
    static const Ladders& instance();                 // from the Controller's data folder
    static Ladders load(const QString& dataDir);      // for tests

    // "" when the joint or stage has no text.
    QString text(Joint j, int stage) const;
    QString unlocks(Joint j, int stage) const;
    int loaded() const { return m_loaded; }           // how many joints have a ladder

private:
    struct Step {
        QString text, unlocks;
    };
    std::array<std::array<Step, 4>, kJointCount> m_steps;
    int m_loaded = 0;
};

} // namespace ironlog
