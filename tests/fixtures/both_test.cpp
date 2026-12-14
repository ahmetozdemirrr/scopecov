#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

extern "C" int both(int a, int b);

TEST_CASE("true true") { CHECK(both(1, 1) == 1); }

TEST_CASE("false true") { CHECK(both(0, 1) == 0); }

TEST_CASE("true false") { CHECK(both(1, 0) == 0); }
