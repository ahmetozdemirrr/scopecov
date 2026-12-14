#include "aggregate/diff.hpp"
#include "aggregate/merge.hpp"
#include "aggregate/runs.hpp"
#include "cli/config.hpp"
#include "cli/plan.hpp"
#include "collect/gcov.hpp"
#include "collect/run.hpp"
#include "collect/target.hpp"
#include "discover/notes.hpp"
#include "parse/gcov_json.hpp"
#include "parse/report_json.hpp"
#include "report/diff.hpp"
#include "report/html.hpp"
#include "report/json.hpp"
#include "report/terminal.hpp"
#include "scope/target.hpp"

#include <scopecov/version.hpp>

#include <algorithm>
#include <atomic>
#include <charconv>
#include <filesystem>
#include <format>
#include <fstream>
#include <iostream>
#include <mutex>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

namespace {

constexpr std::string_view usage = R"(Usage: scopecov [--version | --help]
       scopecov run --config FILE [--test NAME]... [--jobs N] [--lines]
                    [--json FILE] [--html FILE]
       scopecov list --config FILE
       scopecov report (--build-dir DIR | --gcov-json FILE) --target SPEC...
                       [--gcov PATH] [--root DIR] [--json FILE] [--html FILE]
       scopecov diff OLD.json NEW.json [--fail-on-loss]

Targeted gcov coverage for a chosen set of files, line ranges and functions.

Commands:
  run          Run each test (or test case) of the config on its own and report
               the coverage of the scope, with the tests that covered each line
  list         Print the tests that run would run
  report       Print the line, branch and function coverage of each target,
               from the coverage data already in a build directory
  diff         Compare two JSON reports: the lines newly covered and those no
               longer covered, per target, and the tests added or removed

Run options:
  --config FILE  The config (YAML, see docs/config.md)
  --test NAME    Run only this test, or the cases of this entry; repeatable
  --jobs N       Tests run at once (default: collect.jobs of the config, or 1)
  --lines        List every line of the scope with its count and tests

Run and report options:
  --json FILE    Also write the report as JSON (docs/json-report.md)
  --html FILE    Also write the report as a single HTML page, with the source

Report options:
  --build-dir DIR   Directory searched for .gcno/.gcda files (run gcov on them)
  --gcov-json FILE  Read gcov JSON output (gcov --json-format --stdout) instead
  --target SPEC     FILE[:RANGES][@FUNCTIONS], e.g. src/a.c:10-20,42@parse;
                    repeatable; FILE alone means the whole file
  --gcov PATH       gcov to run (default: gcov); it must match the compiler
  --root DIR        Directory relative target paths start from (default: .)

Diff options:
  --fail-on-loss  Exit with status 1 when a target lost coverage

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

namespace fs = std::filesystem;

fs::path as_path(const std::string &utf8) {
    return fs::path(std::u8string(utf8.begin(), utf8.end()));
}

std::string text_of(const fs::path &path) {
    const std::u8string text = path.generic_u8string();
    return {text.begin(), text.end()};
}

struct Outputs {
    std::string json;
    std::string html;
    bool lines = false;
};

// The terminal report, and the JSON and HTML files asked for.
void write_reports(const std::vector<scopecov::TargetCoverage> &targets,
                   const std::vector<scopecov::TestRun> &runs, const Outputs &outputs) {
    scopecov::write_terminal(std::cout, targets, runs, outputs.lines);
    const auto write = [](const std::string &path, const auto &writer) {
        if (path.empty()) {
            return;
        }
        std::ofstream file(as_path(path), std::ios::binary);
        writer(file);
        if (!file) {
            throw std::runtime_error("cannot write " + path);
        }
    };
    write(outputs.json, [&](std::ostream &out) { scopecov::write_json(out, targets, runs); });
    write(outputs.html, [&](std::ostream &out) {
        scopecov::write_html(out, targets, runs, [](const std::string &path) {
            std::ifstream source(as_path(path), std::ios::binary);
            std::optional<std::string> text;
            if (source) {
                std::ostringstream all;
                all << source.rdbuf();
                text = all.str();
            }
            return text;
        });
    });
}

int report(const std::vector<std::string_view> &args) {
    Outputs outputs;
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
        } else if (option == "--json") {
            outputs.json = value;
        } else if (option == "--html") {
            outputs.html = value;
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

    scopecov::GcovOutput output;
    if (gcov_json.empty()) {
        output = scopecov::run_gcov(gcov, scopecov::find_notes(build_dir),
                                    scopecov::gcov_major_version(gcov) >= 14);
        for (const std::string &message : output.messages) {
            std::cerr << "gcov: " << message << '\n';
        }
    } else {
        output.json = read_file(gcov_json);
    }
    const auto files = scopecov::merge(scopecov::parse_gcov_json(output.json));
    auto selected = scopecov::select(files, targets, root);
    scopecov::mark_stale(selected, output.stale_sources);
    write_reports(selected, {}, outputs);
    return 0;
}

int diff_command(const std::vector<std::string_view> &args) {
    std::vector<std::string> files;
    bool fail_on_loss = false;
    for (const std::string_view arg : args) {
        if (arg == "--fail-on-loss") {
            fail_on_loss = true;
        } else if (arg.starts_with("--")) {
            throw UsageError("unknown option " + std::string(arg));
        } else {
            files.emplace_back(arg);
        }
    }
    if (files.size() != 2) {
        throw UsageError("diff takes two JSON reports");
    }
    const auto load = [](const std::string &path) {
        const std::string text = read_file(path);
        try {
            return scopecov::parse_report_json(text);
        } catch (const std::exception &error) {
            throw std::runtime_error(path + ": " + error.what());
        }
    };
    const scopecov::SavedReport before = load(files[0]);
    const scopecov::SavedReport after = load(files[1]);
    const scopecov::RunDiff diff =
        scopecov::diff_runs(before.runs, before.targets, after.runs, after.targets);
    scopecov::write_diff(std::cout, diff);
    return fail_on_loss && diff.lost() ? 1 : 0;
}

scopecov::Config load_config(const std::string &path) {
    const fs::path file = fs::absolute(path);
    const std::u8string dir = file.parent_path().generic_u8string();
    return scopecov::parse_config(read_file(path), std::string(dir.begin(), dir.end()));
}

// The config's scratch directory, emptied first and removed when done: what
// it holds (copies of .gcno files, and .gcda) would otherwise be counted again
// by a report on the build directory it may lie in.
class WorkDir {
public:
    explicit WorkDir(const std::string &path) : path_(as_path(path)) { fs::remove_all(path_); }
    ~WorkDir() {
        std::error_code ignored;
        fs::remove_all(path_, ignored);
    }
    WorkDir(const WorkDir &) = delete;
    WorkDir &operator=(const WorkDir &) = delete;
    const fs::path &path() const { return path_; }

private:
    fs::path path_;
};

std::vector<scopecov::PlannedTest> planned(const scopecov::Config &config, const WorkDir &work) {
    std::vector<scopecov::CtestTest> ctest;
    if (scopecov::needs_ctest(config)) {
        ctest = scopecov::list_ctest(config.ctest, config.build_dir);
    }
    // Listing cases runs the tests; their coverage data must not reach the build tree.
    const auto list = [&work](scopecov::Command command) {
        const fs::path out = work.path() / "list";
        command.line = scopecov::expand(command.line, text_of(out), "");
        return scopecov::run_with_prefix(command, out);
    };
    return scopecov::plan_tests(config, ctest, list);
}

// The scope's coverage from the given .gcno files and the .gcda beside them.
std::vector<scopecov::TargetCoverage> coverage_of(const scopecov::Config &config, bool conditions,
                                                  const std::vector<fs::path> &notes) {
    if (notes.empty()) {
        return scopecov::select({}, config.scope, config.root);
    }
    const scopecov::GcovOutput output = scopecov::run_gcov(config.gcov, notes, conditions);
    auto targets = scopecov::select(scopecov::merge(scopecov::parse_gcov_json(output.json)),
                                    config.scope, config.root);
    scopecov::mark_stale(targets, output.stale_sources);
    return targets;
}

struct RunOptions {
    std::string config;
    std::vector<std::string> tests;
    unsigned jobs = 0;
    Outputs outputs;
};

RunOptions run_options(const std::vector<std::string_view> &args, bool list) {
    RunOptions options;
    for (std::size_t i = 0; i < args.size(); ++i) {
        const std::string_view option = args[i];
        if (option == "--lines" && !list) {
            options.outputs.lines = true;
            continue;
        }
        if (i + 1 == args.size()) {
            throw UsageError("missing value for " + std::string(option));
        }
        const std::string value(args[++i]);
        if (option == "--config") {
            options.config = value;
        } else if (option == "--test" && !list) {
            options.tests.push_back(value);
        } else if (option == "--jobs" && !list) {
            const auto [end, error] =
                std::from_chars(value.data(), value.data() + value.size(), options.jobs);
            if (error != std::errc() || end != value.data() + value.size() || options.jobs == 0) {
                throw UsageError("--jobs needs a positive number");
            }
        } else if (option == "--json" && !list) {
            options.outputs.json = value;
        } else if (option == "--html" && !list) {
            options.outputs.html = value;
        } else {
            throw UsageError("unknown option " + std::string(option));
        }
    }
    if (options.config.empty()) {
        throw UsageError("give --config");
    }
    return options;
}

int list_command(const std::vector<std::string_view> &args) {
    const RunOptions options = run_options(args, true);
    const scopecov::Config config = load_config(options.config);
    const WorkDir work(config.work);
    const scopecov::TargetSession session(config.target, config.root, work.path());
    for (const scopecov::PlannedTest &test : planned(config, work)) {
        std::cout << test.name << '\n';
    }
    return 0;
}

int run_command(const std::vector<std::string_view> &args) {
    const RunOptions options = run_options(args, false);
    const scopecov::Config config = load_config(options.config);
    // Condition coverage needs gcov >= 14 (-g); older gcov rejects the option.
    const bool conditions = scopecov::gcov_major_version(config.gcov) >= 14;
    const WorkDir work_dir(config.work);
    const fs::path &work = work_dir.path();
    const auto notes = scopecov::find_notes(config.build_dir);
    if (notes.empty()) {
        throw std::runtime_error("no .gcno files under " + config.build_dir +
                                 ": build with --coverage first");
    }
    const scopecov::TargetSession session(config.target, config.root, work);
    const auto tests = scopecov::filter_tests(planned(config, work_dir), options.tests);

    // Every line of the scope, with no counts.
    const auto baseline =
        coverage_of(config, conditions, scopecov::mirror_notes(notes, work / "none", false));

    std::vector<scopecov::TestRun> runs(tests.size());
    std::vector<std::string> failures(tests.size());
    std::atomic<std::size_t> next = 0;
    std::size_t done = 0;
    std::mutex progress;
    const auto worker = [&] {
        for (std::size_t i = next++; i < tests.size(); i = next++) {
            const fs::path prefix = work / "runs" / std::to_string(i);
            runs[i].name = tests[i].name;
            bool data = false;
            try {
                runs[i].status = scopecov::run_test(config.target, config.root, tests[i].command,
                                                    tests[i].name, prefix)
                                     .status;
                const auto with_data = scopecov::mirror_notes(notes, prefix, true);
                data = !with_data.empty();
                runs[i].targets = coverage_of(config, conditions, with_data);
            } catch (const std::exception &error) {
                failures[i] = error.what();
            }
            const std::lock_guard lock(progress);
            std::cerr << std::format("[{}/{}] {}", ++done, tests.size(), tests[i].name)
                      << (runs[i].status == 0 ? "" : std::format("  exit {}", runs[i].status))
                      << (data || !failures[i].empty() ? "" : "  (no coverage data)") << '\n';
        }
    };
    const std::size_t jobs = std::min<std::size_t>(options.jobs ? options.jobs : config.jobs,
                                                   std::max<std::size_t>(tests.size(), 1));
    std::vector<std::jthread> threads;
    for (std::size_t j = 1; j < jobs; ++j) {
        threads.emplace_back(worker);
    }
    worker();
    threads.clear();
    for (const std::string &failure : failures) {
        if (!failure.empty()) {
            throw std::runtime_error(failure);
        }
    }

    write_reports(scopecov::combine(baseline, runs), runs, options.outputs);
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
    if (!args.empty() && args[0] == "run") {
        return run_command({args.begin() + 1, args.end()});
    }
    if (!args.empty() && args[0] == "diff") {
        return diff_command({args.begin() + 1, args.end()});
    }
    if (!args.empty() && args[0] == "list") {
        return list_command({args.begin() + 1, args.end()});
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
