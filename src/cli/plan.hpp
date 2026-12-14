#pragma once

#include "cli/config.hpp"
#include "discover/ctest.hpp"

#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace scopecov {

// A test to run in isolation; name is "<entry>" or "<entry>/<case>".
struct PlannedTest {
    std::string name;
    Command command;
};

// Runs a command and returns its output; the planner lists cases with it.
using Lister = std::function<Output(const Command &)>;

// The tests of config, in order. ctest is what CTest lists (needed when a test
// names a CTest test, or when config lists none). std::runtime_error for a
// CTest name that ctest lacks, or a case listing that fails.
std::vector<PlannedTest> plan_tests(const Config &config, const std::vector<CtestTest> &ctest,
                                    const Lister &list);

// Whether plan_tests needs ctest's list for config.
bool needs_ctest(const Config &config);

// The tests whose name is one of names, or starts with "<name>/".
// std::runtime_error for a name that matches none.
std::vector<PlannedTest> filter_tests(std::vector<PlannedTest> tests,
                                      const std::vector<std::string> &names);

} // namespace scopecov
