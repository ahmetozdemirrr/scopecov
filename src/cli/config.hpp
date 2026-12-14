#pragma once

#include "collect/target.hpp"
#include "discover/cases.hpp"
#include "scope/target.hpp"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace scopecov {

// One entry of the config's tests list: a CTest test or a shell command,
// run whole or, with a framework, case by case.
struct TestEntry {
    std::string name;  // defaults to the CTest name
    std::string ctest; // a CTest test name, or
    std::string run;   // a shell command line
    std::string cwd;   // empty: CTest's, or the config's directory
    std::optional<Framework> framework;
    std::vector<std::string> cases; // empty with a framework: every case
};

// scopecov.yaml; see docs/config.md. Paths are absolute, resolved against the
// config file's directory.
struct Config {
    std::string build_dir;
    std::string gcov = "gcov";
    std::string ctest = "ctest";
    std::vector<TestEntry> tests; // empty: every CTest test
    std::vector<Target> scope;
    TargetCommands target;
    std::string root; // what relative scope paths start from
    unsigned jobs = 1;
    std::string work; // scratch directory, default <build_dir>/.scopecov
};

// std::runtime_error naming the line for an invalid config.
Config parse_config(std::string_view text, const std::string &dir);

} // namespace scopecov
