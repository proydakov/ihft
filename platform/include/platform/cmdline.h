#pragma once

#include <bitset>
#include <cstddef>

#ifdef __linux__
#include <sched.h>
#endif

namespace ihft::platform
{

class cmdline
{
public:
    static constexpr std::size_t MAX_CPUS = 1024;

#ifdef __linux__
    static_assert(MAX_CPUS == static_cast<std::size_t>(CPU_SETSIZE), "MAX_CPUS must match CPU_SETSIZE");
#endif

    explicit cmdline(const char* file);

    static constexpr bool is_valid_cpu(unsigned cpu) noexcept
    {
        return cpu < MAX_CPUS;
    }

    bool is_isolated(unsigned cpu) const noexcept
    {
        return is_valid_cpu(cpu) && m_isolated.test(cpu);
    }

    bool is_nohz_fulled(unsigned cpu) const noexcept
    {
        return is_valid_cpu(cpu) && m_nohz_fulled.test(cpu);
    }

    bool is_rcu_nocbsed(unsigned cpu) const noexcept
    {
        return is_valid_cpu(cpu) && m_rcu_nocbsed.test(cpu);
    }

private:
    std::bitset<MAX_CPUS> m_isolated;
    std::bitset<MAX_CPUS> m_nohz_fulled;
    std::bitset<MAX_CPUS> m_rcu_nocbsed;
};

}
