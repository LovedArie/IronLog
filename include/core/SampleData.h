#pragma once
// SampleData.h — a believable 8-week log for demos, screenshots and tests
// ("--demo"). Deterministic: the same `today` always gives the same log,
// and nothing is ever dated today or later, so "Train now" starts fresh.

#include "core/Records.h"

namespace ironlog {

Log makeSampleLog(Date today);

// The profile a new user gets before onboarding: the owner's home kit
// (5–25 lb dumbbells), a gym, and a "limited" place with only a mat.
Profile defaultProfile();

} // namespace ironlog
