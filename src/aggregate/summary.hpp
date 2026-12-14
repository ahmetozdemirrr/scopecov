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
};

Summary summarize(const FileCoverage &file);
Summary &operator+=(Summary &into, const Summary &other);

} // namespace scopecov
