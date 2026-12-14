#pragma once

#include "support/process.hpp"

#include <filesystem>
#include <string>
#include <string_view>

namespace scopecov {

// Commands for a target that is not the host (a board, an emulator), run in
// root; each may use {out} (the test's data directory) and {test} (its name).
struct TargetCommands {
    std::string setup;    // once, before the first test
    std::string reset;    // before each test
    std::string fetch;    // after each test: put its data in {out}
    std::string teardown; // once, after the last test
};

// line with {out} and {test} replaced.
std::string expand(std::string_view line, std::string_view out, std::string_view test);

// target.setup on construction, target.teardown on destruction (a failing
// teardown is reported on stderr). std::runtime_error when setup fails.
class TargetSession {
public:
    TargetSession(const TargetCommands &target, std::string root, std::filesystem::path work);
    ~TargetSession();
    TargetSession(const TargetSession &) = delete;
    TargetSession &operator=(const TargetSession &) = delete;

private:
    const TargetCommands &target_;
    std::string root_;
    std::filesystem::path work_;
};

// Runs one test with its data in prefix: reset, the test (with GCOV_PREFIX,
// for a local process), fetch, then every gcov stream in its output or in
// prefix unpacked to .gcda files there. std::runtime_error when a target
// command fails.
Output run_test(const TargetCommands &target, const std::string &root, Command command,
                const std::string &name, const std::filesystem::path &prefix);

} // namespace scopecov
