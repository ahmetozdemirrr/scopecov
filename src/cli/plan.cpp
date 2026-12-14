#include "cli/plan.hpp"

#include <algorithm>
#include <stdexcept>

namespace scopecov {

bool needs_ctest(const Config &config) {
    return config.tests.empty() || std::ranges::any_of(config.tests, [](const TestEntry &entry) {
               return !entry.ctest.empty();
           });
}

std::vector<PlannedTest> plan_tests(const Config &config, const std::vector<CtestTest> &ctest,
                                    const Lister &list) {
    std::vector<PlannedTest> tests;
    if (config.tests.empty()) {
        for (const CtestTest &test : ctest) {
            tests.push_back({test.name, test.command});
        }
        return tests;
    }
    for (const TestEntry &entry : config.tests) {
        Command command;
        if (!entry.ctest.empty()) {
            const auto it = std::ranges::find(ctest, entry.ctest, &CtestTest::name);
            if (it == ctest.end()) {
                throw std::runtime_error("no CTest test named " + entry.ctest + " in " +
                                         config.build_dir);
            }
            command = it->command;
        } else {
            command.line = entry.run;
            command.cwd = config.root;
        }
        if (!entry.cwd.empty()) {
            command.cwd = entry.cwd;
        }
        if (!entry.framework) {
            tests.push_back({entry.name, command});
            continue;
        }
        std::vector<std::string> cases = entry.cases;
        if (cases.empty()) {
            Command listing = command;
            listing.line += ' ' + list_arguments(*entry.framework);
            const Output output = list(listing);
            if (output.status != 0) {
                throw std::runtime_error("listing the cases of " + entry.name +
                                         " failed (exit status " + std::to_string(output.status) +
                                         ")\n" + output.text);
            }
            cases = parse_case_list(*entry.framework, output.text);
        }
        for (const std::string &name : cases) {
            Command one = command;
            one.line += ' ' + case_arguments(*entry.framework, name);
            tests.push_back({entry.name + '/' + name, one});
        }
    }
    return tests;
}

std::vector<PlannedTest> filter_tests(std::vector<PlannedTest> tests,
                                      const std::vector<std::string> &names) {
    if (names.empty()) {
        return tests;
    }
    const auto matches = [](const std::string &test, const std::string &name) {
        return test == name || test.starts_with(name + '/');
    };
    for (const std::string &name : names) {
        if (std::ranges::none_of(tests,
                                 [&](const PlannedTest &t) { return matches(t.name, name); })) {
            throw std::runtime_error("no test named " + name);
        }
    }
    std::erase_if(tests, [&](const PlannedTest &t) {
        return std::ranges::none_of(names,
                                    [&](const std::string &name) { return matches(t.name, name); });
    });
    return tests;
}

} // namespace scopecov
