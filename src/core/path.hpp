#pragma once

#include <string>
#include <string_view>

namespace scopecov {

// path made absolute against base (when relative) and lexically normalised,
// with '/' separators.
std::string normalize_path(std::string_view path, std::string_view base);

// Whether two normalised paths name the same file: case-insensitive on Windows.
bool same_path(std::string_view a, std::string_view b);

} // namespace scopecov
