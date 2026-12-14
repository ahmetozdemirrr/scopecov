#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace scopecov {

using Count = std::uint64_t;

struct LineRange {
    unsigned first = 0;
    unsigned last = 0;

    bool contains(unsigned line) const { return first <= line && line <= last; }
};

struct Line {
    unsigned number = 0;
    Count count = 0;
    std::vector<Count> branches; // execution count of each branch arc
    std::vector<unsigned> tests; // indices of the test runs that executed the line
};

struct Function {
    std::string name;
    unsigned first_line = 0;
    unsigned last_line = 0;
    Count count = 0;
};

struct FileCoverage {
    std::string path; // absolute, '/' separated
    std::vector<Line> lines;
    std::vector<Function> functions;
};

// The coverage of one scope target. has_data is false when no instrumented
// object compiled the target's file.
struct TargetCoverage {
    std::string label;
    bool has_data = false;
    FileCoverage file;
};

// One test (or test case) run in isolation, and what it covered of each target.
struct TestRun {
    std::string name;
    int status = 0; // exit status
    std::vector<TargetCoverage> targets;
};

} // namespace scopecov
