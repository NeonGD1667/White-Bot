#include "safe_parse.hpp"
#include <cstdio>
#include <cstdlib>

static int fails = 0;
#define CHECK(cond) do { if (!(cond)) { std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); ++fails; } } while(0)

int main() {
    CHECK(wb::parseInt("42").value_or(-1) == 42);
    CHECK(!wb::parseInt(""));
    CHECK(!wb::parseInt("12x"));
    CHECK(!wb::parseInt("999999999999999999999"));
    CHECK(wb::parseInt(" 7 ", 0, 10).value_or(-1) == 7);
    CHECK(!wb::parseInt("11", 0, 10));
    CHECK(wb::parseUll("0x10").value_or(0) == 16);
    CHECK(wb::parseFloat("3.5").value_or(0.f) == 3.5f);
    CHECK(!wb::parseFloat("nope"));
    CHECK(wb::parseDouble("1e-3").value_or(0.0) > 0.0);
    if (fails) { std::printf("%d failures\n", fails); return 1; }
    std::printf("safe_parse_test: all checks passed\n");
    return 0;
}
