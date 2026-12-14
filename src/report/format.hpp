#pragma once

#include "aggregate/summary.hpp"
#include "core/model.hpp"

#include <string>

namespace scopecov {

// "75.0%", or "-" for 0/0.
std::string percent(const Ratio &ratio);

// "#0 false, #1 true/false": the outcomes of a decision not covered.
std::string missing_outcomes(const Condition &decision);

} // namespace scopecov
