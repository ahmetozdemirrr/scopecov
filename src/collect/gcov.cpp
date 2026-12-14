#include "collect/gcov.hpp"

#include "support/process.hpp"

#include <stdexcept>
#include <string_view>

namespace scopecov {

namespace {

// Command lines stay below cmd.exe's limit of 8191 characters.
constexpr std::size_t max_command = 7000;

void split_output(std::string_view output, GcovOutput &result) {
    while (!output.empty()) {
        const std::size_t end = output.find('\n');
        std::string_view line = output.substr(0, end);
        if (line.ends_with('\r')) {
            line.remove_suffix(1);
        }
        if (line.starts_with('{')) {
            result.json.append(line).push_back('\n');
        } else if (!line.empty() && !line.ends_with("assuming not executed")) {
            result.messages.emplace_back(line);
        }
        output.remove_prefix(end == std::string_view::npos ? output.size() : end + 1);
    }
}

} // namespace

GcovOutput run_gcov(const std::string &gcov, const std::vector<std::filesystem::path> &notes) {
    GcovOutput result;
    const std::string base = quote(gcov) + " --branch-probabilities --json-format --stdout";
    Command command{base, {}, {}};
    const auto flush = [&] {
        const Output output = run(command);
        split_output(output.text, result);
        if (output.status != 0) {
            std::string what = gcov + " failed (exit status " + std::to_string(output.status) + ")";
            for (const std::string &message : result.messages) {
                what += "\n  " + message;
            }
            throw std::runtime_error(what);
        }
        command.line = base;
    };
    for (const std::filesystem::path &note : notes) {
        const std::u8string path = note.u8string();
        const std::string argument = quote(std::string(path.begin(), path.end()));
        if (command.line.size() + argument.size() + 1 > max_command && command.line != base) {
            flush();
        }
        command.line += ' ' + argument;
    }
    if (command.line != base) {
        flush();
    }
    return result;
}

} // namespace scopecov
