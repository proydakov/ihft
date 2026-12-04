# ihft::types

This module contains small auxiliary types that are missing from the current standard library.

## box

`box<T>` owns a manually placed object and calls `std::destroy_at` on destruction instead of `delete`.
It is useful together with arena or fixed-pool allocation.

```cpp
template<typename Type>
class box final;
```

Check `has_value()` before using `operator T const&`; a moved-from or released `box` is empty.

Source: [box.h](include/types/box.h)

## function_ref

`function_ref<Ret(Params...)>` is a non-owning reference to a callable. It avoids heap allocation and is intended for function parameters that are not stored beyond the call.

```cpp
template<typename Ret, typename ... Params>
class function_ref<Ret(Params...)> final;
```

The callable must outlive the `function_ref`. Do not store a `function_ref` built from a temporary, and check
`operator bool` before calling an empty instance.

Source: [function_ref.h](include/types/function_ref.h)

## result

`result<T, E>` contains either a value or an error.

```cpp
template<typename Type, typename Error>
class result final;
```

Check `succeeded()`/`failed()` (or `operator bool`) before calling `value()` or `error()`.

Source: [result.h](include/types/result.h)

## scope_exit

`scope_exit` runs a callable from its destructor unless `release()` was called. It is move-only.

```cpp
auto guard = make_scope_exit([&] {
    cleanup();
});
```

Use it for rollback/cleanup paths; keep the callable non-throwing.

Source: [scope_exit.h](include/types/scope_exit.h)

## temp_file

`temp_file` is a test helper: it writes initial content to a file and removes it on destruction.

```cpp
temp_file file("config.toml", toml_text);
```

It does not report open/write failures, so production code should use a checked file abstraction.

Source: [temp_file.h](include/types/temp_file.h)

## Benchmarks

[function_ref benchmark](benchmark/benchmark_function_ref.cpp)
