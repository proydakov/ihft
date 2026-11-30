#include <platform/process_cpu_list.h>
#include <platform/private/cmdline.h>

#include <charconv>

namespace ihft::platform
{

void process_cpu_list(std::string_view cpus, types::function_ref<void(unsigned)> functor)
{
    size_t from{};
    size_t next{};

    do
    {
        next = cpus.find(',', from);
        auto const cpu = cpus.substr(from, (next != std::string_view::npos) ? (next - from) : std::string_view::npos);
        from = next + 1;

        unsigned result{};
        if (auto [p, ec] = std::from_chars(cpu.begin(), cpu.end(), result); ec == std::errc())
        {
            // only 1 cpu in section
            if (p == cpu.end())
            {
                if (result < impl::cmdline::MAX_CPUS) {
                    functor(result);
                }
            }
            // range cpu in section
            else
            {
                if ('-' != *p)
                {
                    return;
                }

                unsigned to_result{};
                auto const [to_p, to_ec] = std::from_chars(p + 1, cpu.end(), to_result);
                if (to_ec == std::errc() && to_p == cpu.end() && result <= to_result)
                {
                    for(auto i = result; i < impl::cmdline::MAX_CPUS; i++)
                    {
                        functor(i);
                        if (i == to_result)
                        {
                            break;
                        }
                    }
                }
            }
        }
    }
    while(next != std::string_view::npos);
}

}
