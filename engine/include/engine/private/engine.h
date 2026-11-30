#pragma once

#include <engine/task_storage.h>
#include <engine/cpus_config.h>

#include <types/result.h>

#include <atomic>
#include <memory>
#include <thread>
#include <vector>

namespace ihft::engine::impl
{

class engine
{
public:
    using engine_result_t = ihft::types::result<std::unique_ptr<engine>, std::string>;

    // The stop flag is borrowed, not owned: it must outlive the returned engine
    // and all of its worker threads. engine_main keeps it in a global for this
    // reason. The engine only reads the flag and never extends its lifetime.
    static engine_result_t create(cpus_config, task_storage, std::atomic_bool const&);
    ~engine();

    engine(engine const&) = delete;
    engine(engine&&) noexcept = delete;

    engine& operator=(engine const&) = delete;
    engine& operator=(engine&&) noexcept = delete;

    bool join();

private:
    engine(cpus_config, task_storage, std::atomic_bool const&);

private:
    std::vector<std::thread> m_threads;
    std::atomic_bool m_failed{false};
    bool m_joined;
};

}
