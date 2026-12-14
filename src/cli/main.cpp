#include "aggregate/merge.hpp"
#include "collect/gcov.hpp"
#include "discover/notes.hpp"
#include "parse/gcov_json.hpp"
#include "report/terminal.hpp"
#include "scope/target.hpp"

#include <scopecov/version.hpp>

#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace {

constexpr std::string_view usage = R"(Usage: scopecov [--version | --help]
       scopecov report (--build-dir DIR | --gcov-json FILE) --target SPEC...
                       [--gcov PATH] [--root DIR]

Targeted gcov coverage for a chosen set of files, line ranges and functions.

Commands:
  report       Print the line, branch and function coverage of each target

Report options:
  --build-dir DIR   Directory searched for .gcno/.gcda files (run gcov on them)
  --gcov-json FILE  Read gcov JSON output (gcov --json-format --stdout) instead
  --target SPEC     FILE[:RANGES][@FUNCTIONS], e.g. src/a.c:10-20,42@parse;
                    repeatable; FILE alone means the whole file
  --gcov PATH       gcov to run (default: gcov); it must match the compiler
  --root DIR        Directory relative target paths start from (default: .)

Options:
  --version  Print the version and exit
  --help     Print this help and exit
)";

class UsageError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

std::string read_file(const std::string &path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        throw std::runtime_error("cannot read " + path);
    }
    std::ostringstream text;
    text << file.rdbuf();
    return text.str();
}

int report(const std::vector<std::string_view> &args) {
    std::string build_dir;
    std::string gcov_json;
    std::string gcov = "gcov";
    std::string root = std::filesystem::current_path().generic_string();
    std::vector<scopecov::Target> targets;
    for (std::size_t i = 0; i < args.size(); ++i) {
        const std::string_view option = args[i];
        if (i + 1 == args.size()) {
            throw UsageError("missing value for " + std::string(option));
        }
        const std::string value(args[++i]);
        if (option == "--build-dir") {
            build_dir = value;
        } else if (option == "--gcov-json") {
            gcov_json = value;
        } else if (option == "--target") {
            targets.push_back(scopecov::parse_target(value));
        } else if (option == "--gcov") {
            gcov = value;
        } else if (option == "--root") {
            root = std::filesystem::absolute(value).generic_string();
        } else {
            throw UsageError("unknown option " + std::string(option));
        }
    }
    if (build_dir.empty() == gcov_json.empty()) {
        throw UsageError("give either --build-dir or --gcov-json");
    }
    if (targets.empty()) {
        throw UsageError("give at least one --target");
    }

    std::string json;
    if (gcov_json.empty()) {
        scopecov::GcovOutput output = scopecov::run_gcov(gcov, scopecov::find_notes(build_dir));
        for (const std::string &message : output.messages) {
            std::cerr << "gcov: " << message << '\n';
        }
        json = std::move(output.json);
    } else {
        json = read_file(gcov_json);
    }
    const auto files = scopecov::merge(scopecov::parse_gcov_json(json));
    scopecov::write_terminal(std::cout, scopecov::select(files, targets, root));
    return 0;
}

int run(const std::vector<std::string_view> &args) {
    if (args.size() == 1 && args[0] == "--version") {
        std::cout << "scopecov " << scopecov::version << '\n';
        return 0;
    }
    if (args.size() == 1 && args[0] == "--help") {
        std::cout << usage;
        return 0;
    }
    if (!args.empty() && args[0] == "report") {
        return report({args.begin() + 1, args.end()});
    }
    throw UsageError(args.empty() ? "no command" : "unknown command " + std::string(args[0]));
}

} // namespace

int main(int argc, char *argv[]) {
    try {
        return run({argv + 1, argv + argc});
    } catch (const UsageError &error) {
        std::cerr << "scopecov: " << error.what() << "\n\n" << usage;
        return 2;
    } catch (const std::exception &error) {
        std::cerr << "scopecov: " << error.what() << '\n';
        return 1;
    }
}
