# ihft::channel

> Do not communicate by sharing memory; instead, share memory by communicating.

## Concept

This module contains code for working with channels. Channels help us transfer data from one thread to another in real time. The IHFT implementation of channels focuses on low latency, reliability and ease of working with code, as far as it is possible to express it in C++. Scalability is sacrificed. The current implementation uses fixed-size heap array as base for circular buffer. There is potentially an implementation on linked lists, which allows to change the capacity at runtime, however, this implementation will slow down the writer's thread in case of a resize.

## Types

The module contains an implementation for four types of channels:

- one writer to one reader (aka single producer single consumer) for POD structs.
- one writer to one reader (aka single producer single consumer) for complex movable classes with RAII support.
- one writer to each reader (aka single producer multiple consumer) for POD structs.
- one writer to each reader (aka single producer multiple consumer) for complex movable classes with RAII support.

## one2each backpressure and reader lifetime

`one2each` is a broadcast-style channel: every event is delivered to every registered reader. All readers share the same ring-buffer slots, so a slot can be reused only after **all** readers have consumed the event.

This is expected behavior and has several consequences:

- `try_write()` never blocks. It returns `false` while the next slot is not free. For `one2each` this usually means the queue is full, but it can also mean that at least one reader has not consumed the next event yet.
- Writer progress depends on the slowest reader. A slow reader applies backpressure to the writer and, indirectly, to all other readers.
- The reader set is fixed at construction. There is no reader registration or deregistration, and `MAX_READERS` is currently 64.
- If a reader stops making progress, exits, or holds an object guard, the writer can remain blocked on that slot forever. Do not stop or destroy a reader while the writer is expected to continue.
- For object queues, the slot is released when the returned guard is destroyed, not when `try_read()` returns. Keep guards short-lived and do not store them in long-lived containers.
- Use one writer thread and one thread per reader. Reader and writer objects are move-only and internally non-atomic; do not share the same reader or writer object between threads.
- Queue capacity should absorb the slowest reader's jitter, but capacity only delays a stall: it does not remove the requirement that every registered reader keeps progressing.

`one2one` does not have this coupling: its writer depends only on its single reader.

## Quick start

Working with channels begins with the creation of a pair `{writer, readers}` using the factory.

```cpp
channel_factory::make<QUEUE_TYPE>(capacity, readers_count) -> optional{producer, consumers}

channel_factory::make<QUEUE_TYPE>(capacity, readers_count, content_allocator) -> optional{producer, consumers}
```

After successful creation, the user can start message passing. Reader and writer objects can be used in arbitrary threads. On the user side a queue is represented by two move-only objects: `reader` and `writer`. Each writer and reader holds a shared pointer to an associated ring buffer. The ring buffer is safely destroyed when the last writer and reader are destroyed.

A typical usage scenario:

```cpp
make_writer_thread([producer = std::move(producer)](){
    ...
    auto data = make_data();
    producer.try_write(std::move(data));
    ...
});

make_reader_thread([consumer = std::move(consumer)](){
    ...
    auto opt = consumer.try_read();
    if (opt)
    {
        auto& data_ref = *opt;
    }
    ...
});
```

### Reader guard lifetime

For object queues `try_read()` returns a move-only guard. The guard is intentionally a non-owning reference to one ring-buffer bucket: adding a `shared_ptr` copy to every successful read would put atomic refcount operations on the hot path. The ring buffer is kept alive by the reader and queue owners. A guard must not outlive the reader that produced it, so do not store guards in long-lived containers and destroy them before the reader/queue goes out of scope.

## How it works

Let's look at the state of a single producer single consumer cyclic buffer with a capacity of 16 in various scenarios.

| Ring buffer state | Description |
| --- | --- |
| ![initial](/.image/channel_initial.jpeg) | Initial state. The ring buffer is empty. The writer and reader sequence numbers are 0. All cells contain the service value that marks an empty slot. |
| ![somedata](/.image/channel_somedata.jpeg) | The ring buffer contains 3 elements. The writer sequence number is 3, the reader sequence number is still 0. The reader can read three elements using `try_read()`. |
| ![nodata](/.image/channel_nodata.jpeg) | The ring buffer is empty. The writer and reader sequence numbers are 3. If `try_read()` is called, the reader receives an empty optional `std::nullopt`. |
| ![full](/.image/channel_full.jpeg) | The ring buffer is full. The writer's `try_write()` returns `false`. The reader can read `capacity()` elements before the writer can reuse the next slot. The writer sequence number is 19, the reader sequence number is 3. |

### Latency

During the latency experiment, the writer thread sends the current high-resolution timestamp to the ring buffer and performs a cache synchronization `fence` between cores. Writing to the queue itself does not imply a fence; it is part of this measurement scenario. Reader threads receive timestamped events, read the current high-resolution timestamp and compute the difference between sending and receiving. Readers record the maximum latency per interval to reduce memory access. Each latency sample covers 32 events, so 512 million events produce 16 million samples. [The full measurement source](measure/data_latency.h). The test program binds threads to isolated processors.

The test machine configuration:

```
~$ uname --all
Linux pro-X570-AORUS-ULTRA 5.15.0-58-generic #64-Ubuntu SMP Thu Jan 5 11:43:13 UTC 2023 x86_64 x86_64 x86_64 GNU/Linux

~$ cat /proc/cmdline
BOOT_IMAGE=/boot/vmlinuz-5.15.0-58-generic ro quiet splash transparent_hugepage=never default_hugepagesz=1G hugepagesz=1G isolcpus=6-11 nohz_full=6-11 rcu_nocbs=6-11 vt.handoff=7

~$ cpu-info
Packages:
    0: AMD Ryzen 9 5900X
Microarchitectures:
    12x Zen 3
Cores:
    0: 1 processor (0), AMD Zen 3
    1: 1 processor (1), AMD Zen 3
    2: 1 processor (2), AMD Zen 3
    3: 1 processor (3), AMD Zen 3
    4: 1 processor (4), AMD Zen 3
    5: 1 processor (5), AMD Zen 3
    6: 1 processor (6), AMD Zen 3
    7: 1 processor (7), AMD Zen 3
    8: 1 processor (8), AMD Zen 3
    9: 1 processor (9), AMD Zen 3
    10: 1 processor (10), AMD Zen 3
    11: 1 processor (11), AMD Zen 3
Logical processors (System ID):
    0 (0): APIC ID 0x00000000
    1 (1): APIC ID 0x00000001
    2 (2): APIC ID 0x00000002
    3 (3): APIC ID 0x00000003
    4 (4): APIC ID 0x00000004
    5 (5): APIC ID 0x00000005
    6 (6): APIC ID 0x00000008
    7 (7): APIC ID 0x00000009
    8 (8): APIC ID 0x0000000a
    9 (9): APIC ID 0x0000000b
    10 (10): APIC ID 0x0000000c
    11 (11): APIC ID 0x0000000d
```

Experiment: Single producer and single consumer.

```
./measure_one2one_stream_pod_queue_latency 6,7 512 4096
usage: ./measure_one2one_stream_pod_queue_latency <cpu-list or #> <total_events> * 10^6 <queue_capacity>
```

| Reader ID | Text report | Hist |
| --- | --- | --- |
| reader 1 | samples: 16000000<br>percentile[50]: 80us<br>percentile[75]: 80us<br>percentile[80]: 80us<br>percentile[95]: 90us<br>percentile[99]: 90us<br>percentile[99.9]: 650us<br>percentile[100]: 6160us | ![img](/.image/channel_one2one.jpeg) |

Experiment: Single producer and two consumers.

```
./measure_one2each_stream_pod_queue_latency 6,7,8 2 512 4096
usage: ./measure_one2each_stream_pod_queue_latency <cpu-list or #> <num_readers> <total_events> * 10^6 <queue_capacity>
```

| Reader ID | Text report | Hist |
| --- | --- | --- |
| reader 1 | samples: 16000000<br>percentile[50]: 130us<br>percentile[75]: 140us<br>percentile[80]: 140us<br>percentile[95]: 140us<br>percentile[99]: 160us<br>percentile[99.9]: 216074us<br>percentile[100]: 223755us | ![img](/.image/channel_one2each2_r0.jpeg) |
| reader 2 | samples: 16000000<br>percentile[50]: 130us<br>percentile[75]: 140us<br>percentile[80]: 140us<br>percentile[95]: 150us<br>percentile[99]: 160us<br>percentile[99.9]: 216034us<br>percentile[100]: 223745us | ![img](/.image/channel_one2each2_r1.jpeg) |

Experiment: Single producer and three consumers.

```
./measure_one2each_stream_pod_queue_latency 6,7,8,9 3 512 4096
usage: ./measure_one2each_stream_pod_queue_latency <cpu-list or #> <num_readers> <total_events> * 10^6 <queue_capacity>
```

| Reader ID | Text report | Hist |
| --- | --- | --- |
| reader 1 | samples: 16000000<br>percentile[50]: 170us<br>percentile[75]: 190us<br>percentile[80]: 200us<br>percentile[95]: 200us<br>percentile[99]: 210us<br>percentile[99.9]: 840us<br>percentile[100]: 225365us | ![img](/.image/channel_one2each3_r0.jpeg) |
| reader 2 | samples: 16000000<br>percentile[50]: 180us<br>percentile[75]: 190us<br>percentile[80]: 200us<br>percentile[95]: 200us<br>percentile[99]: 220us<br>percentile[99.9]: 810us<br>percentile[100]: 215755us | ![img](/.image/channel_one2each3_r1.jpeg) |
| reader 3 | samples: 16000000<br>percentile[50]: 180us<br>percentile[75]: 190us<br>percentile[80]: 200us<br>percentile[95]: 200us<br>percentile[99]: 220us<br>percentile[99.9]: 840us<br>percentile[100]: 225385us | ![img](/.image/channel_one2each3_r2.jpeg) |

## Examples

[echo example](example/echo.cpp)

[ping_pong example](example/ping_pong.cpp)
