#include "support/process.hpp"

#include <array>
#include <cstdio>
#include <stdexcept>

#ifndef _WIN32
#include <sys/wait.h>
#endif

namespace scopecov {

std::string quote(const std::string &argument) {
#ifdef _WIN32
    return '"' + argument + '"';
#else
    std::string quoted = "'";
    for (const char c : argument) {
        quoted += c == '\'' ? std::string("'\''") : std::string(1, c);
    }
    return quoted + "'";
#endif
}

std::string join(const std::vector<std::string> &argv) {
    std::string line;
    for (const std::string &argument : argv) {
        line += (line.empty() ? "" : " ") + quote(argument);
    }
    return line;
}

Output run(const Command &command) {
    std::string line;
#ifdef _WIN32
    if (!command.cwd.empty()) {
        line += "cd /d " + quote(command.cwd) + " && ";
    }
    for (const auto &[name, value] : command.env) {
        line += "set \"" + name + '=' + value + "\" && ";
    }
    // cmd.exe strips one pair of quotes around the whole line.
    line = '"' + line + command.line + " 2>&1\"";
    FILE *pipe = _popen(line.c_str(), "r");
#else
    if (!command.cwd.empty()) {
        line += "cd " + quote(command.cwd) + " && ";
    }
    for (const auto &[name, value] : command.env) {
        line += "export " + name + '=' + quote(value) + " && ";
    }
    line += '(' + command.line + ") 2>&1";
    FILE *pipe = popen(line.c_str(), "r");
#endif
    if (!pipe) {
        throw std::runtime_error("cannot run: " + command.line);
    }
    Output output;
    std::array<char, 65536> buffer;
    while (const std::size_t read = std::fread(buffer.data(), 1, buffer.size(), pipe)) {
        output.text.append(buffer.data(), read);
    }
#ifdef _WIN32
    output.status = _pclose(pipe);
#else
    const int status = pclose(pipe);
    output.status = WIFEXITED(status) ? WEXITSTATUS(status) : -1;
#endif
    return output;
}

} // namespace scopecov
