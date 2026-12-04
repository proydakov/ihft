# ihft::platform

This module provides a bridge for working with the application startup system.

The main class is [ihft::platform::trait](include/platform/platform.h).

```cpp
namespace ihft::platform
{

struct trait
```

It contains a lot of methods for detecting system configuration or change some runtime parameters.

## API overview

- thread affinity: `set_current_thread_cpu`, `reset_current_thread_cpu`;
- thread naming and ids: `set_current_thread_name`, `get_thread_id`;
- memory locking: `lock_memory_pages`;
- low-latency CPU checks: `get_cpu_isolation_status`, `get_cpu_nohz_full_status`, `get_cpu_rcu_nocbs_status`;
- hugepage discovery: `total_1gb_hugepages`, `total_2mb_hugepages`;
- system tuning checks: `is_scaling_governor_use_performance_mode`, `is_hyper_threading_active`,
  `is_swap_active`, `is_transparent_hugepages_active`;
- machine information: `get_total_cpus`.

The Linux implementation reads `/proc/cmdline`, `/proc/meminfo`, `/proc/swaps` and `/sys`.
On macOS, Linux-specific detectors are conservative stubs (`false`/`0`/`true`) and should not be treated as real low-latency validation.

## CPU lists

[process_cpu_list.h](include/platform/process_cpu_list.h) parses CPU lists such as `1,2,3` and `1-3,5-7`.

The current implementation caps ids at `cmdline::MAX_CPUS` (1024).

## Examples

[set_thread_cpu example](example/set_thread_cpu.cpp)

[set_thread_name example](example/set_thread_name.cpp)

[get_platform_info example](example/get_platform_info.cpp)

[core_2_core_latancy example](example/core_2_core_latancy.cpp)

[sysjitter example](example/sysjitter.cpp)

[bogatyr example](example/bogatyr.cpp)

[greek_alphabet example](example/greek_alphabet.cpp)

[china_cities example](example/china_cities.cpp)
