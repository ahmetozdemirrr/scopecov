#include "parse/report_json.hpp"

#include "support/json.hpp"

#include <stdexcept>
#include <string>

namespace scopecov {

namespace {

unsigned number(const json::Value &value) { return static_cast<unsigned>(json::as_uint(value)); }

std::vector<unsigned> numbers(const json::Value &value) {
    std::vector<unsigned> result;
    for (const json::Value &item : json::as_array(value)) {
        result.push_back(number(item));
    }
    return result;
}

Line to_line(const json::Value &value) {
    Line line{number(json::at(value, "line")), json::as_uint(json::at(value, "count")), {}, {}, {}};
    for (const json::Value &count : json::as_array(json::at(value, "branches"))) {
        line.branches.push_back(json::as_uint(count));
    }
    if (const json::Value *conditions = json::find(value, "conditions")) {
        for (const json::Value &decision : json::as_array(*conditions)) {
            line.conditions.push_back({number(json::at(decision, "outcomes")),
                                       numbers(json::at(decision, "not_true")),
                                       numbers(json::at(decision, "not_false"))});
        }
    }
    line.tests = numbers(json::at(value, "tests"));
    return line;
}

TargetCoverage to_target(const json::Value &value) {
    TargetCoverage target;
    target.label = json::as_string(json::at(value, "label"));
    target.has_data = json::as_bool(json::at(value, "has_data"));
    if (const json::Value *stale = json::find(value, "stale")) {
        target.stale = json::as_bool(*stale);
    }
    target.file.path = json::as_string(json::at(value, "path"));
    for (const json::Value &line : json::as_array(json::at(value, "lines"))) {
        target.file.lines.push_back(to_line(line));
    }
    for (const json::Value &f : json::as_array(json::at(value, "functions"))) {
        target.file.functions.push_back(
            {json::as_string(json::at(f, "name")), number(json::at(f, "first_line")),
             number(json::at(f, "last_line")), json::as_uint(json::at(f, "count"))});
    }
    return target;
}

} // namespace

SavedReport parse_report_json(std::string_view text) {
    const json::Value document = json::parse(text);
    const std::uint64_t format = json::as_uint(json::at(document, "format"));
    if (format != 1) {
        throw std::runtime_error("report format " + std::to_string(format) +
                                 " is not supported (this scopecov reads format 1)");
    }
    SavedReport report;
    for (const json::Value &test : json::as_array(json::at(document, "tests"))) {
        const json::Value &status = json::at(test, "status");
        const auto *code = std::get_if<json::Number>(&status.data);
        if (!code) {
            throw json::Error("a test status is not a number");
        }
        report.runs.push_back({json::as_string(json::at(test, "name")), std::stoi(code->text), {}});
    }
    for (const json::Value &target : json::as_array(json::at(document, "targets"))) {
        report.targets.push_back(to_target(target));
    }
    return report;
}

} // namespace scopecov
