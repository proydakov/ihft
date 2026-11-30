# ihft::engine

This module contains a main function for *ihft* applications.

```cpp
namespace ihft::engine
{
    class cpus_config;
    class task_storage;

    using register_tasks_callback_t = types::function_ref<bool(cpus_config const&, task_storage&, std::atomic_bool const&)>;
    using invalid_config_callback_t = types::function_ref<void()>;

    int engine_main(int const argc, char const * const argv[], register_tasks_callback_t, invalid_config_callback_t);
}
```

It provides a comprehensive functionality for:

- parse and validate an application configuration
- validation of the application launch platform
- complex signal handler initialization
- thread initialization and processor bindings
- binding user tasks to execution threads
- waiting for the end of the application

## Stop flag lifetime

`engine` does not own the `std::atomic_bool` stop flag. It is a non-owning reference, so the flag must outlive the engine and all of its worker threads. `engine::join()` waits for the threads to finish, but it does not extend the flag lifetime. `engine_main()` uses a global flag for this reason. If `engine::create()` is used directly, keep the atomic flag alive until `join()` returns.

A task should return after the flag becomes `false`, or observe the flag itself for long-running work; `join()` waits for every task to return. A task returns `true` to continue and `false` to report failure; a `false` result marks the engine as failed, stops the other tasks, and makes `join()` return `false`.

Demonstration in Linux (htop):

![perimeter](/.image/engine_perimeter.png)

## Examples

[engine_perimeter example](example/engine_perimeter.cpp)

[engine_manual_config example](example/engine_manual_config.cpp)
