#include "report/json.hpp"

#include "aggregate/summary.hpp"

#include <format>
#include <string_view>

namespace scopecov {

namespace {

std::string quoted(std::string_view text) {
    std::string out = "\"";
    for (const char c : text) {
        switch (c) {
        case '"':
            out += "\\\"";
            break;
        case '\\':
            out += "\\\\";
            break;
        case '\n':
            out += "\\n";
            break;
        case '\r':
            out += "\\r";
            break;
        case '\t':
            out += "\\t";
            break;
        default:
            if (static_cast<unsigned char>(c) < 0x20) {
                out += std::format("\\u{:04x}", static_cast<unsigned>(c));
            } else {
                out += c;
            }
        }
    }
    return out + '"';
}

template <typename T, typename Write>
void list(std::ostream &out, const std::vector<T> &items, Write write) {
    out << '[';
    for (std::size_t i = 0; i < items.size(); ++i) {
        out << (i ? "," : "");
        write(items[i]);
    }
    out << ']';
}

std::string ratio(const Ratio &r) {
    return std::format(R"({{"covered":{},"total":{}}})", r.covered, r.total);
}

void write_target(std::ostream &out, const TargetCoverage &target) {
    const FileCoverage &file = target.file;
    const Summary summary = summarize(file);
    out << R"({"label":)" << quoted(target.label) << R"(,"path":)" << quoted(file.path)
        << R"(,"has_data":)" << (target.has_data ? "true" : "false") << R"(,"stale":)"
        << (target.stale ? "true" : "false") << R"(,"summary":{"lines":)" << ratio(summary.lines)
        << R"(,"branches":)" << ratio(summary.branches) << R"(,"functions":)"
        << ratio(summary.functions) << R"(,"conditions":)" << ratio(summary.conditions)
        << R"(},"lines":)";
    list(out, file.lines, [&out](const Line &line) {
        out << R"({"line":)" << line.number << R"(,"count":)" << line.count << R"(,"branches":)";
        list(out, line.branches, [&out](Count count) { out << count; });
        out << R"(,"conditions":)";
        list(out, line.conditions, [&out](const Condition &decision) {
            out << R"({"outcomes":)" << decision.outcomes << R"(,"covered":)" << decision.covered()
                << R"(,"not_true":)";
            list(out, decision.not_true, [&out](unsigned c) { out << c; });
            out << R"(,"not_false":)";
            list(out, decision.not_false, [&out](unsigned c) { out << c; });
            out << '}';
        });
        out << R"(,"tests":)";
        list(out, line.tests, [&out](unsigned test) { out << test; });
        out << '}';
    });
    out << R"(,"functions":)";
    list(out, file.functions, [&out](const Function &f) {
        out << R"({"name":)" << quoted(f.name) << R"(,"first_line":)" << f.first_line
            << R"(,"last_line":)" << f.last_line << R"(,"count":)" << f.count << '}';
    });
    out << '}';
}

} // namespace

void write_json(std::ostream &out, const std::vector<TargetCoverage> &targets,
                const std::vector<TestRun> &runs) {
    out << R"({"format":1,"tests":)";
    list(out, runs, [&out](const TestRun &run) {
        out << R"({"name":)" << quoted(run.name) << R"(,"status":)" << run.status << '}';
    });
    out << R"(,"targets":)";
    list(out, targets, [&out](const TargetCoverage &target) { write_target(out, target); });
    out << "}\n";
}

} // namespace scopecov
