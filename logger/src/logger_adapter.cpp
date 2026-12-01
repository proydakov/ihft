#include <logger/logger_adapter.h>
#include <logger/logger_client.h>
#include <logger/logger_listener.h>

#include <logger/private/default_logger_listener.h>
#include <logger/private/logger_impl.h>

#include <platform/platform.h>
#include <platform/cmdline.h>

#include <mutex>
#include <cstring>
#include <cstdlib>
#include <sstream>
#include <iostream>

namespace ihft::logger
{

logger_adapter::logger_client_thread_guard::logger_client_thread_guard()
{
    auto client = logger_client::get_this_thread_client();
    if (nullptr == client)
    {
        m_client = logger_adapter::register_logger_client(global_instance);
        if (m_client)
        {
            m_client->set_thread_id(platform::trait::get_thread_id());
        }
    }
}

logger_adapter::logger_client_thread_guard::~logger_client_thread_guard() noexcept
{
}

struct logger_adapter::aimpl final
{
    static constexpr size_t QUEUE_SIZE = 4 * 1024;

    static void atexit_handler()
    {
        if (logger_adapter::global_instance)
        {
            delete logger_adapter::global_instance;
            logger_adapter::global_instance = nullptr;
        }
    }

    aimpl()
        : m_cindex(0)
        , flags(sstream.flags())
        , precision(sstream.precision())
        , width(sstream.width())
        , listener(std::make_shared<impl::default_logger_listener>())
        , mode(logger_adapter::mode_t::synch)
    {
        unsigned const cpus = platform::trait::get_total_cpus();

        producers.reserve(cpus);
        consumers.reserve(cpus);
    }

    // state mutex
    std::mutex mutex;

    size_t m_cindex;

    std::vector<queue_t::reader_type> consumers;
    std::ostringstream sstream;

    std::ios_base::fmtflags flags;
    std::streamsize precision;
    std::streamsize width;

    std::shared_ptr<logger_listener> listener;

    // rare usage
    logger_adapter::mode_t mode;
    std::vector<std::shared_ptr<logger_client>> producers;
};

logger_adapter* logger_adapter::create_instance()
{
    const int result = std::atexit(aimpl::atexit_handler);

    if (result == 0)
    {
        return new logger_adapter();
    }
    else
    {
        return nullptr;
    }
}

std::shared_ptr<logger_client> logger_adapter::register_logger_client(logger_adapter* adapter)
{
    if (adapter)
    {
        auto& impl = *adapter->m_impl;
        std::unique_lock lock(impl.mutex);

        if(impl.producers.size() == ihft::platform::cmdline::MAX_CPUS)
        {
            return {};
        }

        auto opt = channel::channel_factory::make<queue_t>(aimpl::QUEUE_SIZE, 1, std::make_unique<alloc_t>(aimpl::QUEUE_SIZE));
        if (opt)
        {
            auto& [producer, consumers] = *opt;

            impl.producers.emplace_back(new logger_client(std::move(producer), impl.mode == mode_t::synch));
            impl.consumers.emplace_back(std::move(consumers.front()));

            return impl.producers.back();
        }
    }

    return {};
}

logger_adapter::logger_adapter()
    : m_impl(std::make_unique<aimpl>())
{
    auto client = register_logger_client(this);
    if (client)
    {
        client->set_thread_id(platform::trait::get_thread_id());
    }
    set_thread_name("main");
}

logger_adapter::~logger_adapter()
{
}

bool logger_adapter::dispatch() noexcept
{
    if (global_instance)
    {
        auto& impl = *global_instance->m_impl;

        //
        // In general only logger task own this mutex
        // Other mutex users are very rare guests
        //
        std::unique_lock ulock(impl.mutex);

        size_t i = 0;
        std::shared_ptr<logger_listener> listener;

        for(; i < impl.consumers.size(); i++)
        {
            size_t const cindex = (impl.m_cindex + i) % impl.consumers.size();
            queue_t::reader_type& source = impl.consumers[cindex];

            if (auto opt = source.try_read(); opt)
            {
                logger::logger_event const& event_cref = opt->get_event();

                std::ostringstream& stream = impl.sstream;

                // reset state before next formatting
                stream.clear();
                stream.flags(impl.flags);
                stream.precision(impl.precision);
                stream.width(impl.width);
                stream.str(std::string{});

                event_cref.print_args_to(stream);
                listener = impl.listener;

                // We must create a copy here to avoid UB
                std::string copy = stream.str();

                // I decided to provide a some time-quant for other threads
                ulock.unlock();

                listener->notify(copy);

                break;
            }
        }

        bool const flush = not ulock.owns_lock();
        if (flush)
        {
            ulock.lock();

            if (listener)
            {
                listener->flush();
            }
            impl.m_cindex += i + 1;
            impl.m_cindex %= impl.consumers.size();
        }

        return flush;
    }

    return false;
}

void logger_adapter::change_mode(mode_t newmode) noexcept
{
    if (global_instance)
    {
        auto& impl = *global_instance->m_impl;
        std::unique_lock lock(impl.mutex);

        if (impl.mode != newmode)
        {
            impl.mode = newmode;

            for(auto& p : impl.producers)
            {
                p->set_mode(newmode == mode_t::synch);
            }
        }
    }
}

void logger_adapter::set_thread_name(const char * const tname) noexcept
{
    auto client = logger_client::get_this_thread_client();
    if (nullptr != client)
    {
        const char* const real_tname = tname ? tname : "unknown";

        char array[16] = {'\0'};
        strncpy(array, real_tname, strnlen(real_tname, sizeof(array) - 1));
        client->set_thread_name(array);
    }
}

void logger_adapter::replace_listener(std::shared_ptr<logger_listener> listener) noexcept
{
    if (global_instance and listener)
    {
        auto& impl = *global_instance->m_impl;
        std::unique_lock lock(impl.mutex);

        impl.listener = std::move(listener);
    }
}

}
