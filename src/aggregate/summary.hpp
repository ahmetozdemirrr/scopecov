#pragma once

#include "core/model.hpp"

namespace scopecov {

struct Ratio {
    Count covered = 0;
    Count total = 0;
};

struct Summary {
    Ratio lines;
    Ratio branches;
    Ratio functions;
    Ratio conditions; // condition outcomes (MC/DC); 0/0 without -fcondition-coverage
};

Summary summarize(const FileCoverage &file);
Summary &operator+=(Summary &into, const Summary &other);

} // namespace scopecov
