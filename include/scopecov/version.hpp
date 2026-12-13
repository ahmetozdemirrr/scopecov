#pragma once

#include <string_view>

namespace scopecov {

// Single source of truth for the project version; CMake reads it from here.
inline constexpr std::string_view version = "0.0.1";

} // namespace scopecov
