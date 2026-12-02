#include <catch2/catch_test_macros.hpp>

#include <timer/timer.h>

#include <iostream>

using namespace ihft::timer;

TEST_CASE("cpu_counter")
{
    auto const t1 = cpu_counter();

    cpu_pause();

    auto const t2 = cpu_counter();

    std::cout << "CPU COUNTER VALUE t1: " << t1 << " t2: " << t2 << std::endl;

    REQUIRE(t2 >= t1);
}
