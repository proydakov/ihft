# ihft::timer

This module contains low-level helpers for measuring and waiting on CPU time.

```cpp
namespace ihft::timer
{

inline std::uint64_t cpu_counter() noexcept;
inline void cpu_pause() noexcept;

}
```

## cpu_counter

`cpu_counter` reads the platform tick counter:

- x86_64: `RDTSCP`;
- aarch64 Linux: `CNTVCT_EL0`, currently multiplied by 100 as a rough x86 comparison;
- aarch64 macOS: `mach_absolute_time()`;
- other architectures: returns `0`.

The value is a platform-specific counter, not portable nanoseconds or core cycles. Use it only for differences
measured on the same CPU. For wall-clock time use `std::chrono::steady_clock`.

## cpu_pause

`cpu_pause` emits the native spin-wait hint:

- x86_64: `PAUSE`;
- aarch64/arm: `YIELD`;
- other architectures: `std::atomic_signal_fence`.

It does not sleep or yield to the OS scheduler.

## Benchmarks

[timer benchmark](benchmark/benchmark_timer.cpp)
