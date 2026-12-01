#pragma once

#include "ring_buffer_factory.h"
#include "one2each_seqnum_bucket.h"

#include <limits>
#include <optional>

namespace ihft::channel::impl
{

// buffer
template<typename event_t, typename counter_t>
using one2each_seqnum_stream_ring_buffer_t = std::shared_ptr<impl::one2each_seqnum_bucket<event_t, counter_t>>;

template<typename event_t, typename counter_t>
class one2each_seqnum_stream_queue_impl final
{
public:
    using bucket_type = impl::one2each_seqnum_bucket<event_t, counter_t>;
    using ring_buffer_type = one2each_seqnum_stream_ring_buffer_t<event_t, counter_t>;
    using counter_type = one2each_seqnum_queue_constant<counter_t>;

    // CA - content allocator type
    // CD - content deleter type
    // RA - region allocator type. Used for ring buffer allocation
    template<typename CA, typename CD, typename RA = std::allocator<bucket_type>>
    one2each_seqnum_stream_queue_impl(std::size_t n, std::unique_ptr<CA, CD> content_allocator, RA region_allocator = RA())
        : m_storage(ring_buffer_factory::make(n, std::move(content_allocator), std::move(region_allocator)))
        , m_next_bucket(counter_type::MIN_EVENT_SEQ_NUM)
        , m_storage_mask(n - 1)
        , m_next_seq_num(counter_type::MIN_EVENT_SEQ_NUM)
        , m_next_reader_id(counter_type::MIN_READER_ID)
    {
    }

    // RA - region allocator type. Used for ring buffer allocation
    template<typename RA = std::allocator<bucket_type>>
    one2each_seqnum_stream_queue_impl(std::size_t n, RA region_allocator = RA())
        : m_storage(ring_buffer_factory::make(n, std::move(region_allocator)))
        , m_next_bucket(counter_type::MIN_EVENT_SEQ_NUM)
        , m_storage_mask(n - 1)
        , m_next_seq_num(counter_type::MIN_EVENT_SEQ_NUM)
        , m_next_reader_id(counter_type::MIN_READER_ID)
    {
    }

    one2each_seqnum_stream_queue_impl(one2each_seqnum_stream_queue_impl&&) noexcept = default;

    one2each_seqnum_stream_queue_impl& operator=(one2each_seqnum_stream_queue_impl&&) noexcept = delete;
    one2each_seqnum_stream_queue_impl(const one2each_seqnum_stream_queue_impl&) = delete;
    one2each_seqnum_stream_queue_impl& operator=(const one2each_seqnum_stream_queue_impl&) = delete;

    template<typename R>
    std::optional<R> create_reader() noexcept
    {
        auto const next_id = m_next_reader_id++;
        if (next_id < counter_type::MAX_READERS)
        {
            return R(m_storage, m_storage_mask, next_id);
        }
        else
        {
            m_next_reader_id--;
            return std::nullopt;
        }
    }

    bool try_write(event_t&& event, counter_t counter) noexcept
    {
        static_assert(std::is_nothrow_move_constructible<event_t>::value);

        auto& bucket = m_storage.get()[m_next_bucket];
        if (bucket.m_counter.load(std::memory_order_acquire) == counter_type::EMPTY_DATA_MARK)
        {
            counter_t const seqn = m_next_seq_num & counter_type::SEQNUM_MASK;
            std::construct_at(reinterpret_cast<event_t*>(&bucket.m_storage), std::move(event));
            bucket.m_counter.store(counter, std::memory_order_relaxed);
            bucket.m_seqn.store(seqn, std::memory_order_release);

            m_next_seq_num++;
            m_next_bucket = m_next_seq_num & m_storage_mask;

            return true;
        }
        else
        {
            return false;
        }
    }

    std::size_t capacity() const noexcept
    {
        return m_storage_mask + 1;
    }

    std::size_t readers_mask() const noexcept
    {
        constexpr std::size_t bits = std::numeric_limits<std::size_t>::digits;
        auto const count = static_cast<std::size_t>(m_next_reader_id);

        // MAX_READERS equals the size_t width, so the full mask can't be
        // produced by a shift (shifting by the width is undefined).
        return (count >= bits) ? std::numeric_limits<std::size_t>::max()
                               : ((std::size_t{1} << count) - 1);
    }

    std::size_t readers_count() const noexcept
    {
        return m_next_reader_id;
    }

private:
    ring_buffer_type m_storage;
    std::size_t m_next_bucket;
    std::size_t m_storage_mask;
    counter_t m_next_seq_num;
    counter_t m_next_reader_id;
};

}
