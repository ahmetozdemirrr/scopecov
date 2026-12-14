#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

extern "C" int sign(int x);

TEST_CASE("positive") { CHECK(sign(5) == 1); }

TEST_CASE("negative") { CHECK(sign(-5) == -1); }
