#include <catch2/catch_test_macros.hpp>

#include <platform/cmdline.h>
#include <platform/process_cpu_list.h>
#include <types/temp_file.h>

#include <string>
#include <vector>
#include <iostream>

using namespace ihft::types;

namespace
{

template<typename T>
std::ostream& operator<<(std::ostream& os, std::vector<T> const& vec)
{
    os << "[ ";
    for(auto const& elem : vec)
    {
        os << elem << ' ';
    }
    os << "]";
    return os;
}

}

void test_impl(temp_file const& file, std::vector<unsigned> result)
{
    std::vector<unsigned> data_isolated;
    std::vector<unsigned> data_nohz_fulled;
    std::vector<unsigned> data_rcu_nocbsed;

    ihft::platform::cmdline cmdline(file.fpath().c_str());

    for(unsigned cpu = 0; cpu < 64; cpu++)
    {
        if (cmdline.is_isolated(cpu))
        {
            data_isolated.push_back(cpu);
        }

        if (cmdline.is_nohz_fulled(cpu))
        {
            data_nohz_fulled.push_back(cpu);
        }

        if (cmdline.is_rcu_nocbsed(cpu))
        {
            data_rcu_nocbsed.push_back(cpu);
        }
    }

    REQUIRE( data_isolated == result );
    REQUIRE( data_nohz_fulled == result );
    REQUIRE( data_rcu_nocbsed == result );
}

TEST_CASE("test_1")
{
    temp_file file("cmdline_1.txt",
        "BOOT_IMAGE=/boot/vmlinuz-3.16.0-44-generic auto noprompt priority=critical locale=en_US isolcpus=3,5,7 nohz_full=3,5,7 rcu_nocbs=3,5,7 quiet\r\n");

    test_impl(file, {3,5,7});
}

TEST_CASE("test_2")
{
    temp_file file("cmdline_2.txt",
        "BOOT_IMAGE=/boot/vmlinuz-3.16.0-44-generic auto noprompt priority=critical locale=en_US quiet nohz_full=9,17,2 rcu_nocbs=9,17,2 isolcpus=9,17,2\r\n");

    test_impl(file, {2,9,17});
}

TEST_CASE("test_3")
{
    temp_file file("cmdline_3.txt",
        "BOOT_IMAGE=/boot/vmlinuz-3.16.0-44-generic auto noprompt priority=critical quiet isolcpus=8-11,17 nohz_full=8-11,17 rcu_nocbs=8-11,17 locale=en_US\r\n");

    test_impl(file, {8,9,10,11,17});
}

TEST_CASE("test_4")
{
    temp_file file("cmdline_4.txt",
        "BOOT_IMAGE=/boot/vmlinuz-3.16.0-44-generic auto noprompt priority=critical quiet isolcpus=1-abc locale=en_US\r\n");

    test_impl(file, {});
}

TEST_CASE("test_5")
{
    temp_file file("cmdline_5.txt",
        "BOOT_IMAGE=/boot/vmlinuz-3.16.0-44-generic auto noprompt priority=critical quiet isolcpus=1A3 locale=en_US\r\n");

    test_impl(file, {});
}

namespace
{

std::vector<unsigned> collect_cpu_list(std::string_view cpus)
{
    std::vector<unsigned> result;
    ihft::platform::process_cpu_list(cpus, [&result](unsigned cpu) { result.push_back(cpu); });
    return result;
}

}

TEST_CASE("process_cpu_list: list and ranges")
{
    REQUIRE( collect_cpu_list("1,2,3") == std::vector<unsigned>{1, 2, 3} );
    REQUIRE( collect_cpu_list("1-3,5-7") == std::vector<unsigned>{1, 2, 3, 5, 6, 7} );
}

TEST_CASE("process_cpu_list: ignores malformed tokens")
{
    REQUIRE( collect_cpu_list("3-5junk").empty() );
    REQUIRE( collect_cpu_list("5-3").empty() );
}

TEST_CASE("process_cpu_list: caps ranges at MAX_CPUS")
{
    constexpr std::size_t max_cpus = ihft::platform::cmdline::MAX_CPUS;

    auto const capped = collect_cpu_list("0-4294967295");
    REQUIRE( capped.size() == max_cpus );
    REQUIRE( capped.front() == 0u );
    REQUIRE( capped.back() == static_cast<unsigned>(max_cpus - 1) );

    REQUIRE( collect_cpu_list("4294967295-4294967295").empty() );
    REQUIRE( collect_cpu_list("4294967294-4294967295").empty() );
    REQUIRE( collect_cpu_list("1000-4294967295").size() == max_cpus - 1000 );
}

TEST_CASE("process_cpu_list: caps single cpu ids at MAX_CPUS")
{
    REQUIRE( collect_cpu_list("1023") == std::vector<unsigned>{1023u} );
    REQUIRE( collect_cpu_list("1024").empty() );
    REQUIRE( collect_cpu_list("4294967295").empty() );
    REQUIRE( collect_cpu_list("1023,1024,1025") == std::vector<unsigned>{1023u} );
}

TEST_CASE("cmdline ignores cpu ids outside the bitset")
{
    // 1100 >= cmdline::MAX_CPUS (1024) must be ignored instead of aborting.
    temp_file file("cmdline_high.txt",
        "BOOT_IMAGE=/boot/vmlinuz auto isolcpus=1-3,1100 nohz_full=1-3,1100 rcu_nocbs=1-3,1100 quiet\r\n");

    test_impl(file, {1, 2, 3});
}

TEST_CASE("cmdline out-of-range cpu query returns false")
{
    temp_file file("cmdline_high_query.txt",
        "BOOT_IMAGE=/boot/vmlinuz auto isolcpus=2 nohz_full=2 rcu_nocbs=2 quiet\r\n");

    ihft::platform::cmdline cmdline(file.fpath().c_str());

    REQUIRE( cmdline.is_isolated(2) );
    REQUIRE_FALSE( cmdline.is_isolated(9999) );
    REQUIRE_FALSE( cmdline.is_nohz_fulled(9999) );
    REQUIRE_FALSE( cmdline.is_rcu_nocbsed(9999) );
}
