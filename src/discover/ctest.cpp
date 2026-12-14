#include "discover/ctest.hpp"

#include "support/json.hpp"

#include <stdexcept>

namespace scopecov {

std::vector<CtestTest> parse_ctest_json(std::string_view text) {
    try {
        const json::Value document = json::parse(text);
        std::vector<CtestTest> tests;
        const json::Value *list = json::find(document, "tests");
        if (!list) {
            return tests;
        }
        for (const json::Value &test : json::as_array(*list)) {
            const json::Value *argv = json::find(test, "command");
            if (!argv || json::as_array(*argv).empty()) {
                continue;
            }
            CtestTest entry;
            entry.name = json::as_string(json::at(test, "name"));
            std::vector<std::string> words;
            for (const json::Value &word : json::as_array(*argv)) {
                words.push_back(json::as_string(word));
            }
            entry.command.line = join(words);
            if (const json::Value *properties = json::find(test, "properties")) {
                for (const json::Value &property : json::as_array(*properties)) {
                    const std::string &name = json::as_string(json::at(property, "name"));
                    const json::Value &value = json::at(property, "value");
                    if (name == "WORKING_DIRECTORY") {
                        entry.command.cwd = json::as_string(value);
                    } else if (name == "ENVIRONMENT") {
                        for (const json::Value &pair : json::as_array(value)) {
                            const std::string &text_pair = json::as_string(pair);
                            const std::size_t equals = text_pair.find('=');
                            if (equals != std::string::npos) {
                                entry.command.env.emplace_back(text_pair.substr(0, equals),
                                                               text_pair.substr(equals + 1));
                            }
                        }
                    }
                }
            }
            tests.push_back(std::move(entry));
        }
        return tests;
    } catch (const json::Error &error) {
        throw std::runtime_error(std::string("unexpected ctest output: ") + error.what());
    }
}

std::vector<CtestTest> list_ctest(const std::string &ctest, const std::string &build_dir) {
    const Output output =
        run({quote(ctest) + " --test-dir " + quote(build_dir) + " --show-only=json-v1", {}, {}});
    if (output.status != 0) {
        throw std::runtime_error(ctest + " failed (exit status " + std::to_string(output.status) +
                                 ")\n" + output.text);
    }
    // ctest may print warnings before the document.
    const std::size_t start = output.text.find('{');
    if (start == std::string::npos) {
        throw std::runtime_error("unexpected ctest output:\n" + output.text);
    }
    return parse_ctest_json(std::string_view(output.text).substr(start));
}

} // namespace scopecov
