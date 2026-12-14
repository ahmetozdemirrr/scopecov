#pragma once

#include "support/process.hpp"

#include <string>
#include <string_view>
#include <vector>

namespace scopecov {

// A test that CTest knows: its name and the command it runs, with the
// WORKING_DIRECTORY and ENVIRONMENT properties it was given.
struct CtestTest {
    std::string name;
    Command command;
};

// The tests of `ctest --show-only=json-v1` output. Tests without a command
// (e.g. NOT_AVAILABLE in this configuration) are left out.
// std::runtime_error for malformed output.
std::vector<CtestTest> parse_ctest_json(std::string_view text);

// The tests CTest finds in build_dir. std::runtime_error when ctest fails.
std::vector<CtestTest> list_ctest(const std::string &ctest, const std::string &build_dir);

} // namespace scopecov
