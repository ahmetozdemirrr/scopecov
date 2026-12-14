#include "parse/gcov_json.hpp"

#include "core/path.hpp"
#include "support/json.hpp"

#include <algorithm>

namespace scopecov {

namespace {

unsigned line_number(const json::Value &value) {
    return static_cast<unsigned>(json::as_uint(value));
}

std::vector<unsigned> indices(const json::Value &value) {
    std::vector<unsigned> result;
    for (const json::Value &index : json::as_array(value)) {
        result.push_back(line_number(index));
    }
    std::ranges::sort(result);
    return result;
}

// gcov -g: {"count": outcomes, "covered": n, "not_covered_true": [..],
// "not_covered_false": [..]}.
Condition to_condition(const json::Value &value) {
    return {static_cast<unsigned>(json::as_uint(json::at(value, "count"))),
            indices(json::at(value, "not_covered_true")),
            indices(json::at(value, "not_covered_false"))};
}

Line to_line(const json::Value &value) {
    Line line{
        line_number(json::at(value, "line_number")), json::as_uint(json::at(value, "count")), {}};
    if (const json::Value *branches = json::find(value, "branches")) {
        for (const json::Value &branch : json::as_array(*branches)) {
            line.branches.push_back(json::as_uint(json::at(branch, "count")));
        }
    }
    if (const json::Value *conditions = json::find(value, "conditions")) {
        for (const json::Value &condition : json::as_array(*conditions)) {
            line.conditions.push_back(to_condition(condition));
        }
    }
    return line;
}

Function to_function(const json::Value &value) {
    const json::Value *demangled = json::find(value, "demangled_name");
    return {json::as_string(demangled ? *demangled : json::at(value, "name")),
            line_number(json::at(value, "start_line")), line_number(json::at(value, "end_line")),
            json::as_uint(json::at(value, "execution_count"))};
}

void read_document(const json::Value &document, std::vector<FileCoverage> &files) {
    const std::string &cwd = json::as_string(json::at(document, "current_working_directory"));
    for (const json::Value &file : json::as_array(json::at(document, "files"))) {
        FileCoverage coverage{normalize_path(json::as_string(json::at(file, "file")), cwd), {}, {}};
        for (const json::Value &line : json::as_array(json::at(file, "lines"))) {
            coverage.lines.push_back(to_line(line));
        }
        for (const json::Value &function : json::as_array(json::at(file, "functions"))) {
            coverage.functions.push_back(to_function(function));
        }
        files.push_back(std::move(coverage));
    }
}

} // namespace

std::vector<FileCoverage> parse_gcov_json(std::string_view text) {
    std::vector<FileCoverage> files;
    while (!text.empty()) {
        const std::size_t end = text.find('\n');
        const std::string_view line = text.substr(0, end);
        if (line.find_first_not_of(" \t\r") != std::string_view::npos) {
            read_document(json::parse(line), files);
        }
        text.remove_prefix(end == std::string_view::npos ? text.size() : end + 1);
    }
    return files;
}

} // namespace scopecov
