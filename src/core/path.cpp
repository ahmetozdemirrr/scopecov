#include "core/path.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>

namespace scopecov {

namespace {

std::filesystem::path to_path(std::string_view text) {
    return std::filesystem::path(std::u8string(text.begin(), text.end()));
}

} // namespace

std::string normalize_path(std::string_view path, std::string_view base) {
    std::filesystem::path result = to_path(path);
    if (result.is_relative()) {
        result = to_path(base) / result;
    }
    const std::u8string text = result.lexically_normal().generic_u8string();
    return {text.begin(), text.end()};
}

bool same_path(std::string_view a, std::string_view b) {
#ifdef _WIN32
    return std::ranges::equal(
        a, b, [](unsigned char x, unsigned char y) { return std::tolower(x) == std::tolower(y); });
#else
    return a == b;
#endif
}

} // namespace scopecov
