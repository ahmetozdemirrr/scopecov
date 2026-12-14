#include "collect/target.hpp"

#include "collect/run.hpp"
#include "collect/stream.hpp"

#include <format>
#include <iostream>
#include <stdexcept>
#include <utility>

namespace scopecov {

namespace fs = std::filesystem;

namespace {

std::string text_of(const fs::path &path) {
    const std::u8string text = path.generic_u8string();
    return {text.begin(), text.end()};
}

void run_step(std::string_view what, const std::string &line, const std::string &root,
              const fs::path &out, const std::string &test) {
    if (line.empty()) {
        return;
    }
    const Output output = run({expand(line, text_of(out), test), root, {}});
    if (output.status != 0) {
        throw std::runtime_error(std::format("target {} failed (exit status {}){}\n{}", what,
                                             output.status, test.empty() ? "" : " for " + test,
                                             output.text));
    }
}

} // namespace

std::string expand(std::string_view line, std::string_view out, std::string_view test) {
    std::string result;
    while (!line.empty()) {
        if (line.starts_with("{out}")) {
            result += out;
            line.remove_prefix(5);
        } else if (line.starts_with("{test}")) {
            result += test;
            line.remove_prefix(6);
        } else {
            result += line.front();
            line.remove_prefix(1);
        }
    }
    return result;
}

TargetSession::TargetSession(const TargetCommands &target, std::string root, fs::path work)
    : target_(target), root_(std::move(root)), work_(std::move(work)) {
    run_step("setup", target_.setup, root_, work_, "");
}

TargetSession::~TargetSession() {
    try {
        run_step("teardown", target_.teardown, root_, work_, "");
    } catch (const std::exception &error) {
        std::cerr << "scopecov: " << error.what() << '\n';
    }
}

Output run_test(const TargetCommands &target, const std::string &root, Command command,
                const std::string &name, const fs::path &prefix) {
    fs::create_directories(prefix);
    run_step("reset", target.reset, root, prefix, name);
    command.line = expand(command.line, text_of(prefix), name);
    Output output = run_with_prefix(command, prefix);
    run_step("fetch", target.fetch, root, prefix, name);
    unpack_streams(prefix, output.text);
    return output;
}

} // namespace scopecov
