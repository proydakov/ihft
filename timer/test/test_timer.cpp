#include <catch2/catch_test_macros.hpp>

#include <timer/timer.h>

using namespace ihft::timer;

TEST_CASE("cpu_counter")
{
    auto const t1 = cpu_counter();

    auto const t2 = cpu_counter();

    REQUIRE(t2 > t1);
}
