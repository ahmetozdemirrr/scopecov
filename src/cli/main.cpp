#include "scopecov/version.hpp"

#include <iostream>
#include <string_view>

namespace {

constexpr std::string_view usage = R"(Usage: scopecov [option]

Targeted coverage analysis on top of gcov data (early stage: no analysis yet).

Options:
  -h, --help     Show this help and exit
  -v, --version  Show version and exit
)";

} // namespace

int main(int argc, char *argv[]) {
    const std::string_view arg = argc > 1 ? argv[1] : "--help";

    if (argc == 2 && (arg == "--version" || arg == "-v")) {
        std::cout << "scopecov " << scopecov::version << '\n';
        return 0;
    }
    if (argc <= 2 && (arg == "--help" || arg == "-h")) {
        std::cout << usage;
        return 0;
    }
    std::cerr << "scopecov: unrecognized arguments\n\n" << usage;
    return 2;
}
