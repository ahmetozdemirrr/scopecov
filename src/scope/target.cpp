#include "scope/target.hpp"

#include "core/path.hpp"

#include <algorithm>
#include <charconv>
#include <stdexcept>

namespace scopecov {

namespace {

std::vector<std::string_view> split(std::string_view text, char separator) {
    std::vector<std::string_view> parts;
    while (true) {
        const std::size_t end = text.find(separator);
        parts.push_back(text.substr(0, end));
        if (end == std::string_view::npos) {
            return parts;
        }
        text.remove_prefix(end + 1);
    }
}

bool to_line(std::string_view text, unsigned &line) {
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), line);
    return error == std::errc() && end == text.data() + text.size() && line > 0;
}

// The ranges of text ("10-20,42"), or false when text is not a range list.
bool to_ranges(std::string_view text, std::vector<LineRange> &ranges) {
    for (const std::string_view part : split(text, ',')) {
        const std::size_t dash = part.find('-');
        LineRange range;
        if (!to_line(part.substr(0, dash), range.first)) {
            return false;
        }
        range.last = range.first;
        if (dash != std::string_view::npos && !to_line(part.substr(dash + 1), range.last)) {
            return false;
        }
        if (range.last < range.first) {
            throw std::invalid_argument("line range " + std::string(part) + " is reversed");
        }
        ranges.push_back(range);
    }
    return true;
}

bool names(const Function &function, std::string_view name) {
    const std::string &full = function.name;
    return full == name ||
           (full.starts_with(name) && full.size() > name.size() && full[name.size()] == '(');
}

std::vector<LineRange> ranges_of(const Target &target, const FileCoverage &file) {
    std::vector<LineRange> ranges = target.ranges;
    for (const std::string &name : target.functions) {
        const auto it = std::ranges::find_if(file.functions,
                                             [&name](const Function &f) { return names(f, name); });
        if (it == file.functions.end()) {
            throw std::runtime_error(target.label + ": no function '" + name + "' in " + file.path);
        }
        ranges.push_back({it->first_line, it->last_line});
    }
    return ranges;
}

FileCoverage restrict(const FileCoverage &file, const std::vector<LineRange> &ranges) {
    if (ranges.empty()) {
        return file;
    }
    FileCoverage result{file.path, {}, {}};
    for (const Line &line : file.lines) {
        if (std::ranges::any_of(ranges, [&line](LineRange r) { return r.contains(line.number); })) {
            result.lines.push_back(line);
        }
    }
    for (const Function &function : file.functions) {
        if (std::ranges::any_of(ranges, [&function](LineRange r) {
                return function.first_line <= r.last && r.first <= function.last_line;
            })) {
            result.functions.push_back(function);
        }
    }
    return result;
}

} // namespace

Target parse_target(std::string_view spec) {
    Target target{std::string(spec), {}, {}, {}};
    if (const std::size_t at = spec.rfind('@'); at != std::string_view::npos) {
        for (const std::string_view name : split(spec.substr(at + 1), ',')) {
            if (name.empty()) {
                throw std::invalid_argument("empty function name in target " + target.label);
            }
            target.functions.emplace_back(name);
        }
        spec = spec.substr(0, at);
    }
    if (const std::size_t colon = spec.rfind(':'); colon != std::string_view::npos) {
        if (to_ranges(spec.substr(colon + 1), target.ranges)) {
            spec = spec.substr(0, colon);
        } else {
            target.ranges.clear();
        }
    }
    if (spec.empty()) {
        throw std::invalid_argument("no file in target " + target.label);
    }
    target.file = spec;
    return target;
}

std::vector<TargetCoverage> select(const std::vector<FileCoverage> &files,
                                   const std::vector<Target> &targets, std::string_view root) {
    std::vector<TargetCoverage> result;
    for (const Target &target : targets) {
        const std::string path = normalize_path(target.file, root);
        const auto it = std::ranges::find_if(
            files, [&path](const FileCoverage &f) { return same_path(f.path, path); });
        if (it == files.end()) {
            result.push_back({target.label, false, {path, {}, {}}});
        } else {
            result.push_back({target.label, true, restrict(*it, ranges_of(target, *it))});
        }
    }
    return result;
}

void mark_stale(std::vector<TargetCoverage> &targets, const std::vector<std::string> &sources) {
    for (TargetCoverage &target : targets) {
        const std::string &path = target.file.path;
        for (std::string source : sources) {
            std::ranges::replace(source, '\\', '/');
            while (source.starts_with("./")) {
                source.erase(0, 2);
            }
            if (source.empty() || source.size() > path.size()) {
                continue;
            }
            const std::string tail = path.substr(path.size() - source.size());
            const bool boundary = source.size() == path.size() ||
                                  path[path.size() - source.size() - 1] == '/' ||
                                  source.front() == '/';
            if (boundary && same_path(tail, source)) {
                target.stale = true;
            }
        }
    }
}

} // namespace scopecov
