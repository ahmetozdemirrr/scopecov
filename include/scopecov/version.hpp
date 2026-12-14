#pragma once

#include <string_view>

#ifndef SCOPECOV_VERSION
#error "SCOPECOV_VERSION is set by the build (CMakeLists.txt)"
#endif

namespace scopecov {

inline constexpr std::string_view version = SCOPECOV_VERSION;

} // namespace scopecov
