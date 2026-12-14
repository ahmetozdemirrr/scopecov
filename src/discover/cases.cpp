#include "discover/cases.hpp"

#include "support/process.hpp"

namespace scopecov {

namespace {

std::vector<std::string_view> lines_of(std::string_view text) {
    std::vector<std::string_view> lines;
    while (!text.empty()) {
        const std::size_t end = text.find('\n');
        std::string_view line = text.substr(0, end);
        if (line.ends_with('\r')) {
            line.remove_suffix(1);
        }
        lines.push_back(line);
        text.remove_prefix(end == std::string_view::npos ? text.size() : end + 1);
    }
    return lines;
}

std::string_view trim(std::string_view text) {
    const std::size_t first = text.find_first_not_of(" \t");
    if (first == std::string_view::npos) {
        return {};
    }
    return text.substr(first, text.find_last_not_of(" \t") - first + 1);
}

// name with a backslash before each of special.
std::string escape(const std::string &name, std::string_view special) {
    std::string out;
    for (const char c : name) {
        if (special.find(c) != std::string_view::npos) {
            out += '\\';
        }
        out += c;
    }
    return out;
}

std::string replace_commas(std::string name) {
    for (char &c : name) {
        c = c == ',' ? '?' : c;
    }
    return name;
}

} // namespace

std::optional<Framework> parse_framework(std::string_view name) {
    if (name == "doctest") {
        return Framework::doctest;
    }
    if (name == "gtest") {
        return Framework::gtest;
    }
    if (name == "catch2") {
        return Framework::catch2;
    }
    return std::nullopt;
}

std::string list_arguments(Framework framework) {
    switch (framework) {
    case Framework::doctest:
        return "--list-test-cases --no-intro=true --no-version=true";
    case Framework::gtest:
        return "--gtest_list_tests";
    case Framework::catch2:
        return "--list-tests --verbosity quiet";
    }
    return {};
}

std::vector<std::string> parse_case_list(Framework framework, std::string_view text) {
    std::vector<std::string> names;
    std::string suite; // gtest
    for (const std::string_view line : lines_of(text)) {
        switch (framework) {
        case Framework::doctest:
            // Names between "[doctest] ..." and "=====" lines.
            if (!line.starts_with("[doctest]") && !line.starts_with("====") &&
                !trim(line).empty()) {
                names.emplace_back(line);
            }
            break;
        case Framework::gtest: {
            // "Suite." then "  Test" lines; "  # GetParam() = ..." comments.
            std::string_view entry = line.substr(0, line.find("  #"));
            if (trim(entry).empty()) {
                break;
            }
            if (entry.starts_with(' ')) {
                names.push_back(suite + std::string(trim(entry)));
            } else {
                suite = std::string(trim(entry));
            }
            break;
        }
        case Framework::catch2:
            if (!trim(line).empty()) {
                names.emplace_back(line);
            }
            break;
        }
    }
    return names;
}

std::string case_arguments(Framework framework, const std::string &name) {
    switch (framework) {
    case Framework::doctest:
        // "," separates filters; "?" matches any one character.
        return quote("--test-case=" + replace_commas(name));
    case Framework::gtest:
        return quote("--gtest_filter=" + name);
    case Framework::catch2:
        return quote(escape(name, "\\,[]"));
    }
    return {};
}

} // namespace scopecov
