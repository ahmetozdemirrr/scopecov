#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace scopecov {

// A unit test framework whose cases scopecov can list and run one at a time.
enum class Framework { doctest, gtest, catch2 };

// "doctest", "gtest" or "catch2"; nullopt otherwise.
std::optional<Framework> parse_framework(std::string_view name);

// The arguments that make a test executable list its cases.
std::string list_arguments(Framework framework);

// The case names in what the executable printed for list_arguments.
std::vector<std::string> parse_case_list(Framework framework, std::string_view text);

// The arguments that make a test executable run only the case name, quoted
// for the shell.
std::string case_arguments(Framework framework, const std::string &name);

} // namespace scopecov
