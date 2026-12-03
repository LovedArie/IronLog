#pragma once
// CoachData.h — loads sport profiles (data/sports/*.json) and prehab blocks
// (data/prehab.json) into the core structs (arc42 §8.22).

#include <QString>
#include <vector>

#include "core/Prehab.h"

namespace ironlog {

class CoachData {
public:
    // Loaded once from the Controller's data folder (":/data").
    static const CoachData& instance();
    // For tests: read from another folder.
    static CoachData load(const QString& dataDir);

    const std::vector<SportProfile>& sports() const { return m_sports; }
    const SportProfile* sport(const std::string& id) const;
    const prehab::Data& prehab() const { return m_prehab; }

private:
    std::vector<SportProfile> m_sports;
    prehab::Data m_prehab;
};

} // namespace ironlog
