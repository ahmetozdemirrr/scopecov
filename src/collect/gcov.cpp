#include "collect/gcov.hpp"

#include <array>
#include <cstdio>
#include <stdexcept>
#include <string_view>

#ifndef _WIN32
#include <sys/wait.h>
#endif

namespace scopecov {

namespace {

// Command lines stay below cmd.exe's limit of 8191 characters.
constexpr std::size_t max_command = 7000;

std::string quote(const std::string &argument) {
#ifdef _WIN32
    return '"' + argument + '"';
#else
    std::string quoted = "'";
    for (const char c : argument) {
        quoted += c == '\'' ? std::string("'\\''") : std::string(1, c);
    }
    return quoted + "'";
#endif
}

// The output of command, stderr included; its exit status in status.
std::string run(const std::string &command, int &status) {
#ifdef _WIN32
    // cmd.exe strips one pair of quotes around the whole line.
    FILE *pipe = _popen(('"' + command + " 2>&1\"").c_str(), "r");
#else
    FILE *pipe = popen((command + " 2>&1").c_str(), "r");
#endif
    if (!pipe) {
        throw std::runtime_error("cannot run: " + command);
    }
    std::string output;
    std::array<char, 65536> buffer;
    while (const std::size_t read = std::fread(buffer.data(), 1, buffer.size(), pipe)) {
        output.append(buffer.data(), read);
    }
#ifdef _WIN32
    status = _pclose(pipe);
#else
    const int wait_status = pclose(pipe);
    status = WIFEXITED(wait_status) ? WEXITSTATUS(wait_status) : -1;
#endif
    return output;
}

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
    std::string command = base;
    const auto flush = [&] {
        int status = 0;
        split_output(run(command, status), result);
        if (status != 0) {
            std::string what = gcov + " failed (exit status " + std::to_string(status) + ")";
            for (const std::string &message : result.messages) {
                what += "\n  " + message;
            }
            throw std::runtime_error(what);
        }
        command = base;
    };
    for (const std::filesystem::path &note : notes) {
        const std::u8string path = note.u8string();
        const std::string argument = quote(std::string(path.begin(), path.end()));
        if (command.size() + argument.size() + 1 > max_command && command != base) {
            flush();
        }
        command += ' ' + argument;
    }
    if (command != base) {
        flush();
    }
    return result;
}

} // namespace scopecov
