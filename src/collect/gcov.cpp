#include "collect/gcov.hpp"

#include "support/process.hpp"

#include <charconv>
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
        constexpr std::string_view newer = ":source file is newer than notes file";
        if (line.starts_with('{')) {
            result.json.append(line).push_back('\n');
        } else if (const std::size_t at = line.find(newer); at != std::string_view::npos) {
            result.stale_sources.emplace_back(line.substr(0, at));
        } else if (!line.empty() && !line.ends_with("assuming not executed") &&
                   !line.starts_with("(the message is displayed only once")) {
            result.messages.emplace_back(line);
        }
        output.remove_prefix(end == std::string_view::npos ? output.size() : end + 1);
    }
}

} // namespace

unsigned gcov_major_version(const std::string &gcov) {
    const Output output = run({quote(gcov) + " --version", {}, {}});
    return output.status == 0 ? parse_gcov_version(output.text) : 0;
}

unsigned parse_gcov_version(std::string_view text) {
    // "gcov (Ubuntu 14.2.0-4ubuntu2) 14.2.0": the last word of the first line.
    std::string_view first = text.substr(0, text.find('\n'));
    while (!first.empty() && (first.back() == '\r' || first.back() == ' ')) {
        first.remove_suffix(1);
    }
    const std::string_view version = first.substr(first.rfind(' ') + 1);
    unsigned major = 0;
    const auto [end, error] =
        std::from_chars(version.data(), version.data() + version.size(), major);
    return error == std::errc() && end != version.data() + version.size() && *end == '.' ? major
                                                                                         : 0;
}

GcovOutput run_gcov(const std::string &gcov, const std::vector<std::filesystem::path> &notes,
                    bool conditions) {
    GcovOutput result;
    const std::string base = quote(gcov) + " --branch-probabilities --json-format --stdout" +
                             (conditions ? " --conditions" : "");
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
