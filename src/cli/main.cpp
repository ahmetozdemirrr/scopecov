#include <scopecov/version.hpp>

#include <iostream>
#include <string_view>

namespace {

constexpr std::string_view usage = R"(Usage: scopecov [--version | --help]

Targeted gcov coverage for a chosen set of files and line ranges.
Early stage: no analysis commands yet.

Options:
  --version  Print the version and exit
  --help     Print this help and exit
)";

} // namespace

int main(int argc, char *argv[]) {
    if (argc == 2) {
        const std::string_view arg = argv[1];
        if (arg == "--version") {
            std::cout << "scopecov " << scopecov::version << '\n';
            return 0;
        }
        if (arg == "--help") {
            std::cout << usage;
            return 0;
        }
    }
    std::cerr << usage;
    return 2;
}
