#include "cli/config.hpp"
#include "cli/plan.hpp"

#include <doctest/doctest.h>

#include <stdexcept>

using namespace scopecov;

TEST_CASE("config: every key, paths resolved against the config's directory") {
    const Config config = parse_config(R"y(
build:
  dir: out
  gcov: gcov-14
  ctest: /opt/ctest
tests:
  - unit
  - ctest: parser
    name: p
    framework: gtest
    cases: [Lexer.Empty]
  - run: ./tool --self-test
    name: tool
    cwd: tools
scope:
  - src/a.c:3-5
  - file: src/b.c
    lines: [10-20, 42]
    functions: [parse]
collect:
  jobs: 4
  work: tmp
)y",
                                       "/p");
    CHECK(config.build_dir == "/p/out");
    CHECK(config.gcov == "gcov-14");
    CHECK(config.ctest == "/opt/ctest");
    CHECK(config.root == "/p");
    REQUIRE(config.tests.size() == 3);
    CHECK(config.tests[0].ctest == "unit");
    CHECK(config.tests[0].name == "unit");
    CHECK(config.tests[1].name == "p");
    CHECK(config.tests[1].framework == Framework::gtest);
    CHECK(config.tests[1].cases == std::vector<std::string>{"Lexer.Empty"});
    CHECK(config.tests[2].run == "./tool --self-test");
    CHECK(config.tests[2].cwd == "/p/tools");
    REQUIRE(config.scope.size() == 2);
    CHECK(config.scope[0].ranges.size() == 1);
    CHECK(config.scope[1].file == "src/b.c");
    CHECK(config.scope[1].ranges.size() == 2);
    CHECK(config.scope[1].functions == std::vector<std::string>{"parse"});
    CHECK(config.jobs == 4);
    CHECK(config.work == "/p/tmp");
}

TEST_CASE("config: defaults") {
    const Config config = parse_config("build:\n  dir: b\nscope: [a.c]\n", "/p");
    CHECK(config.gcov == "gcov");
    CHECK(config.tests.empty());
    CHECK(config.jobs == 1);
    CHECK(config.work == "/p/b/.scopecov");
}

TEST_CASE("config: mistakes name their line") {
    CHECK_THROWS_WITH_AS(parse_config("build:\n  dir: b\n  gocv: x\nscope: [a.c]\n", "/p"),
                         "config line 3: unknown key gocv", std::runtime_error);
    CHECK_THROWS_WITH_AS(parse_config("scope: [a.c]\n", "/p"), "config line 1: build is required",
                         std::runtime_error);
    CHECK_THROWS_WITH_AS(parse_config("build: {dir: b}\nscope: [a.c]\n", "/p"),
                         doctest::Contains("not supported"), std::runtime_error);
    CHECK_THROWS_WITH_AS(parse_config("build:\n  dir: b\nscope:\n  - a.c:9-1\n", "/p"),
                         doctest::Contains("config line 4"), std::runtime_error);
    CHECK_THROWS_WITH_AS(parse_config("build:\n  dir: b\ntests:\n  - run: x\nscope: [a.c]\n", "/p"),
                         "config line 4: a run test needs a name", std::runtime_error);
    CHECK_THROWS_WITH_AS(
        parse_config("build:\n  dir: b\ntests:\n  - ctest: x\n    framework: nunit\n"
                     "scope: [a.c]\n",
                     "/p"),
        "config line 5: framework must be doctest, gtest or catch2", std::runtime_error);
    CHECK_THROWS_WITH_AS(
        parse_config("build:\n  dir: b\nscope: [a.c]\ncollect:\n  jobs: 0\n", "/p"),
        "config line 5: jobs must be a positive number", std::runtime_error);
}

TEST_CASE("plan: CTest tests, run lines and cases") {
    const Config config = parse_config(R"y(
build:
  dir: b
tests:
  - ctest: unit
    framework: doctest
  - run: ./tool
    name: tool
    framework: catch2
    cases: ["a, [b]"]
scope: [a.c]
)y",
                                       "/p");
    const std::vector<CtestTest> ctest{{"unit", {"/b/unit", "/b", {{"K", "v"}}}}};
    std::vector<std::string> listed;
    const auto list = [&listed](const Command &command) {
        listed.push_back(command.line);
        return Output{0, "[doctest] listing\n=====\nfirst\nsecond, too\n=====\n[doctest] 2\n"};
    };
    const std::vector<PlannedTest> tests = plan_tests(config, ctest, list);
    REQUIRE(listed.size() == 1);
    CHECK(listed[0] == "/b/unit --list-test-cases --no-intro=true --no-version=true");
    REQUIRE(tests.size() == 3);
    CHECK(tests[0].name == "unit/first");
    CHECK(tests[0].command.line == "/b/unit " + quote("--test-case=first"));
    CHECK(tests[0].command.cwd == "/b");
    CHECK(tests[0].command.env.size() == 1);
    CHECK(tests[1].name == "unit/second, too");
    CHECK(tests[1].command.line == "/b/unit " + quote("--test-case=second? too"));
    CHECK(tests[2].name == "tool/a, [b]");
    CHECK(tests[2].command.line == "./tool " + quote("a\\, \\[b\\]"));
    CHECK(tests[2].command.cwd == "/p");

    CHECK(filter_tests(tests, {"unit"}).size() == 2);
    CHECK(filter_tests(tests, {"tool/a, [b]"}).size() == 1);
    CHECK_THROWS_AS(filter_tests(tests, {"uni"}), std::runtime_error);

    const Config missing = parse_config("build:\n  dir: b\ntests: [other]\nscope: [a.c]\n", "/p");
    CHECK_THROWS_AS(plan_tests(missing, ctest, list), std::runtime_error);
}

TEST_CASE("plan: no tests in the config means every CTest test") {
    const Config config = parse_config("build:\n  dir: b\nscope: [a.c]\n", "/p");
    CHECK(needs_ctest(config));
    const std::vector<CtestTest> ctest{{"one", {"x", "", {}}}, {"two", {"y", "", {}}}};
    const auto tests = plan_tests(config, ctest, [](const Command &) { return Output{}; });
    REQUIRE(tests.size() == 2);
    CHECK(tests[1].name == "two");
}
