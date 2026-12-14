#pragma once

#include <string>
#include <utility>
#include <vector>

namespace scopecov {

struct Command {
    std::string line; // a shell command line (sh, or cmd.exe on Windows)
    std::string cwd;  // empty: the current directory
    std::vector<std::pair<std::string, std::string>> env;
};

struct Output {
    int status = 0;
    std::string text; // stdout and stderr
};

// argument as one word of a shell command line.
std::string quote(const std::string &argument);
// argv as a shell command line.
std::string join(const std::vector<std::string> &argv);

// Runs command and waits for it. std::runtime_error when it cannot start.
Output run(const Command &command);

} // namespace scopecov
