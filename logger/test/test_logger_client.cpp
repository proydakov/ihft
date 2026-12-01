#include <catch2/catch_test_macros.hpp>

#include <logger/logger.h>
#include <logger/logger_event.h>
#include <logger/logger_client.h>
#include <logger/logger_adapter.h>
#include <logger/logger_listener.h>

#include <thread>

using namespace ihft::logger;

namespace
{
    class test_logger_listener final : public logger_listener
    {
    public:
        test_logger_listener()
            : m_cnt()
        {
        }

        void notify(std::string_view view) override
        {
            m_cnt++;
            m_last = view;
        }

        void flush() override
        {
        }

        std::size_t m_cnt;
        std::string m_last;
    };
}

TEST_CASE("log simple event")
{
    auto uniq = std::make_shared<test_logger_listener>();

    REQUIRE( uniq );

    auto& listener = *uniq.get();

    logger_adapter::replace_listener(std::move(uniq));

    // A null replacement must not clear the current listener.
    logger_adapter::replace_listener(nullptr);

    REQUIRE( logger_client::get_this_thread_client() );

    auto client = logger_client::get_this_thread_client();

    REQUIRE( client );

    for(size_t i = 1; i <= 3; i++)
    {
        auto event_slab = client->active_event_slab();

        auto event = std::construct_at(event_slab, "args constexpr: {} {} iter: {}", "C++", "IHFT", i);

        REQUIRE( listener.m_cnt == i - 1 );

        REQUIRE( client->try_log_event(event) );

        REQUIRE( listener.m_cnt == i );
        REQUIRE( listener.m_last == "args constexpr: C++ IHFT iter: " + std::to_string(i));
    }
}

TEST_CASE("dispatch drains events from stopped producer threads")
{
    auto listener = std::make_shared<test_logger_listener>();

    REQUIRE( listener );

    logger_adapter::replace_listener(listener);
    logger_adapter::change_mode(logger_adapter::mode_t::async);

    // Drop anything left by earlier test cases before taking the baseline.
    while (logger_adapter::dispatch()) {}

    auto const before = listener->m_cnt;

    std::thread producer([] {
        logger_adapter::logger_client_thread_guard guard;

        for(size_t i = 1; i <= 3; i++)
        {
            IHFT_LOG_INFO("async event: {}", i);
        }
    });
    producer.join();

    // Async mode must not deliver immediately; the producer thread is gone.
    REQUIRE( listener->m_cnt == before );

    // This is the shutdown sequence used by engine_main.
    while (logger_adapter::dispatch()) {}

    REQUIRE( listener->m_cnt == before + 3 );

    logger_adapter::change_mode(logger_adapter::mode_t::synch);
}
