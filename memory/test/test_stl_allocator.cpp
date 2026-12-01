#include <catch2/catch_test_macros.hpp>

#include <csignal>
#include <cstdint>
#include <exception>
#include <memory>

#include <sys/wait.h>
#include <unistd.h>

namespace
{
    constexpr int ABORT_EXIT_CODE = 42;

    [[noreturn]] void abort_handler(int) noexcept
    {
        ::_exit(ABORT_EXIT_CODE);
    }

    [[noreturn]] void terminate_handler() noexcept
    {
        ::_exit(ABORT_EXIT_CODE);
    }

    template<typename F>
    void require_abort(F&& action)
    {
        pid_t const pid = ::fork();
        REQUIRE( pid >= 0 );

        if (pid == 0)
        {
            struct sigaction handler{};
            handler.sa_handler = &abort_handler;
            sigemptyset(&handler.sa_mask);
            (void)::sigaction(SIGABRT, &handler, nullptr);

            (void)std::set_terminate(&terminate_handler);

            action();
            ::_exit(0);
        }

        int status = 0;
        REQUIRE( ::waitpid(pid, &status, 0) == pid );
        REQUIRE( WIFEXITED(status) );
        REQUIRE( WEXITSTATUS(status) == ABORT_EXIT_CODE );
    }
}

TEST_CASE("std::allocator allocation above max_size aborts")
{
    using allocator_t = std::allocator<std::uint64_t>;

    allocator_t allocator;
    auto const max_size = std::allocator_traits<allocator_t>::max_size(allocator);
    auto const invalid_size = max_size + 1;

    require_abort([&] {
        // volatile prevents the compiler from eliding the unused allocation.
        // max_size + 1 is rejected by the allocator before operator new, so
        // sanitizers do not try to process an enormous allocation request.
        std::uint64_t* volatile ptr = allocator.allocate(invalid_size);
        (void)ptr;
    });
}
