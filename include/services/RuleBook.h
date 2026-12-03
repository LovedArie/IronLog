#pragma once
// RuleBook.h — loads the gates, triggers and goal tests from
// data/rules/*.json into a rules::RuleSet (arc42 §8.19, §8.22).
//
// A rule with a mistake (an unknown stat, a broken condition) is left out
// and named in the error list: a typo in a data file must never fire an offer.

#include <QString>
#include <QStringList>

#include "core/Rules.h"

namespace ironlog {

class RuleBook {
public:
    // Loaded once from the Controller's data folder (":/data/rules").
    static const rules::RuleSet& instance();
    // For tests: read from another folder. `errors` gets one line per problem.
    static rules::RuleSet load(const QString& dataDir, QStringList* errors = nullptr);
};

} // namespace ironlog
