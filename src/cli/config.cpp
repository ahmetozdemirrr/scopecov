#include "cli/config.hpp"

#include "core/path.hpp"
#include "support/yaml.hpp"

#include <charconv>
#include <initializer_list>
#include <stdexcept>

namespace scopecov {

namespace {

[[noreturn]] void fail(const yaml::Node &node, const std::string &what) {
    throw std::runtime_error("config line " + std::to_string(node.line) + ": " + what);
}

const yaml::Mapping &mapping(const yaml::Node &node, std::string_view what) {
    const auto *value = std::get_if<yaml::Mapping>(&node.data);
    if (!value) {
        fail(node, std::string(what) + " must be a mapping");
    }
    return *value;
}

const yaml::Sequence &sequence(const yaml::Node &node, std::string_view what) {
    const auto *value = std::get_if<yaml::Sequence>(&node.data);
    if (!value) {
        fail(node, std::string(what) + " must be a list");
    }
    return *value;
}

const std::string &scalar(const yaml::Node &node, std::string_view what) {
    const auto *value = std::get_if<std::string>(&node.data);
    if (!value) {
        fail(node, std::string(what) + " must be a single value");
    }
    return *value;
}

std::vector<std::string> scalars(const yaml::Node &node, std::string_view what) {
    std::vector<std::string> values;
    for (const yaml::Node &item : sequence(node, what)) {
        values.push_back(scalar(item, what));
    }
    return values;
}

void check_keys(const yaml::Node &node, const yaml::Mapping &map,
                std::initializer_list<std::string_view> known) {
    for (const auto &[key, value] : map) {
        bool found = false;
        for (const std::string_view k : known) {
            found = found || key == k;
        }
        if (!found) {
            fail(value, "unknown key " + key);
        }
    }
    (void)node;
}

const yaml::Node *find(const yaml::Mapping &map, std::string_view key) {
    for (const auto &[k, value] : map) {
        if (k == key) {
            return &value;
        }
    }
    return nullptr;
}

std::string join_list(const std::vector<std::string> &items) {
    std::string text;
    for (const std::string &item : items) {
        text += (text.empty() ? "" : ",") + item;
    }
    return text;
}

TestEntry test_entry(const yaml::Node &node, const std::string &dir) {
    TestEntry entry;
    if (const auto *name = std::get_if<std::string>(&node.data)) {
        entry.ctest = *name; // "- name" is short for "- ctest: name"
        entry.name = *name;
        return entry;
    }
    const yaml::Mapping &map = mapping(node, "a test");
    check_keys(node, map, {"ctest", "run", "name", "cwd", "framework", "cases"});
    if (const yaml::Node *v = find(map, "ctest")) {
        entry.ctest = scalar(*v, "ctest");
    }
    if (const yaml::Node *v = find(map, "run")) {
        entry.run = scalar(*v, "run");
    }
    if (entry.ctest.empty() == entry.run.empty()) {
        fail(node, "a test needs either ctest or run");
    }
    entry.name = entry.ctest;
    if (const yaml::Node *v = find(map, "name")) {
        entry.name = scalar(*v, "name");
    }
    if (entry.name.empty()) {
        fail(node, "a run test needs a name");
    }
    if (entry.name.find('/') != std::string::npos) {
        fail(node, "a test name must not contain /");
    }
    if (const yaml::Node *v = find(map, "cwd")) {
        entry.cwd = normalize_path(scalar(*v, "cwd"), dir);
    }
    if (const yaml::Node *v = find(map, "framework")) {
        entry.framework = parse_framework(scalar(*v, "framework"));
        if (!entry.framework) {
            fail(*v, "framework must be doctest, gtest or catch2");
        }
    }
    if (const yaml::Node *v = find(map, "cases")) {
        if (!entry.framework) {
            fail(*v, "cases need a framework");
        }
        entry.cases = scalars(*v, "cases");
    }
    return entry;
}

Target scope_entry(const yaml::Node &node) {
    if (const auto *spec = std::get_if<std::string>(&node.data)) {
        try {
            return parse_target(*spec); // "- FILE[:RANGES][@FUNCTIONS]"
        } catch (const std::invalid_argument &error) {
            fail(node, error.what());
        }
    }
    const yaml::Mapping &map = mapping(node, "a scope entry");
    check_keys(node, map, {"file", "lines", "functions"});
    const yaml::Node *file = find(map, "file");
    if (!file) {
        fail(node, "a scope entry needs a file");
    }
    std::string spec = scalar(*file, "file");
    if (const yaml::Node *v = find(map, "lines")) {
        spec += ':' + join_list(scalars(*v, "lines"));
    }
    if (const yaml::Node *v = find(map, "functions")) {
        spec += '@' + join_list(scalars(*v, "functions"));
    }
    try {
        return parse_target(spec);
    } catch (const std::invalid_argument &error) {
        fail(node, error.what());
    }
}

} // namespace

Config parse_config(std::string_view text, const std::string &dir) {
    yaml::Node document;
    try {
        document = yaml::parse(text);
    } catch (const yaml::Error &error) {
        throw std::runtime_error(std::string("config: ") + error.what());
    }
    Config config;
    config.root = normalize_path(dir, dir);
    const yaml::Mapping &top = mapping(document, "the config");
    check_keys(document, top, {"build", "target", "tests", "scope", "collect"});

    const yaml::Node *build = find(top, "build");
    if (!build) {
        fail(document, "build is required");
    }
    const yaml::Mapping &build_map = mapping(*build, "build");
    check_keys(*build, build_map, {"dir", "gcov", "ctest"});
    const yaml::Node *build_dir = find(build_map, "dir");
    if (!build_dir) {
        fail(*build, "build needs a dir");
    }
    config.build_dir = normalize_path(scalar(*build_dir, "dir"), dir);
    if (const yaml::Node *v = find(build_map, "gcov")) {
        config.gcov = scalar(*v, "gcov");
    }
    if (const yaml::Node *v = find(build_map, "ctest")) {
        config.ctest = scalar(*v, "ctest");
    }

    if (const yaml::Node *target = find(top, "target")) {
        const yaml::Mapping &map = mapping(*target, "target");
        check_keys(*target, map, {"setup", "reset", "fetch", "teardown"});
        const auto command = [&map](std::string_view key, std::string &into) {
            if (const yaml::Node *v = find(map, key)) {
                into = scalar(*v, key);
            }
        };
        command("setup", config.target.setup);
        command("reset", config.target.reset);
        command("fetch", config.target.fetch);
        command("teardown", config.target.teardown);
    }

    if (const yaml::Node *tests = find(top, "tests")) {
        for (const yaml::Node &item : sequence(*tests, "tests")) {
            config.tests.push_back(test_entry(item, dir));
        }
    }

    const yaml::Node *scope = find(top, "scope");
    if (!scope) {
        fail(document, "scope is required");
    }
    for (const yaml::Node &item : sequence(*scope, "scope")) {
        config.scope.push_back(scope_entry(item));
    }
    if (config.scope.empty()) {
        fail(*scope, "scope is empty");
    }

    config.work = config.build_dir + "/.scopecov";
    if (const yaml::Node *collect = find(top, "collect")) {
        const yaml::Mapping &map = mapping(*collect, "collect");
        check_keys(*collect, map, {"jobs", "work"});
        if (const yaml::Node *v = find(map, "jobs")) {
            const std::string &jobs = scalar(*v, "jobs");
            const auto [end, error] =
                std::from_chars(jobs.data(), jobs.data() + jobs.size(), config.jobs);
            if (error != std::errc() || end != jobs.data() + jobs.size() || config.jobs == 0) {
                fail(*v, "jobs must be a positive number");
            }
        }
        if (const yaml::Node *v = find(map, "work")) {
            config.work = normalize_path(scalar(*v, "work"), dir);
        }
    }
    return config;
}

} // namespace scopecov
