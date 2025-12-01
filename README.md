# Lock-Free SPSC Queue

A bounded, single-producer single-consumer lock-free queue implemented in C++17.

## Overview

Lock-free queues enable high-throughput producer-consumer patterns without mutex contention. In GPU systems, they're used in data loading pipelines, multi-GPU coordination, and anywhere the CPU must keep pace with GPU compute without becoming a bottleneck.

## Usage

```cpp
#include "spsc_queue.hpp"

SPSCQueue<int, 1024> queue;

// Producer thread
queue.push(42);

// Consumer thread
int val;
if (queue.pop(val)) {
    // use val
}
```

## Memory Ordering Explained

### The Problem

Without atomics, concurrent reads and writes to `head_` and `tail_` are data races, undefined behavior in C++. But atomics alone aren't enough. Without memory ordering, the compiler and CPU can reorder operations. A consumer might see an updated `tail_` index before the data at that index is actually written. Acquire-release ordering ensures that when the consumer sees a new `tail_`, the corresponding buffer write is guaranteed to be visible.

### Push Operation

```cpp
bool push(const T& item) {

    // The producer is the only writer to tail_.
    // Reading your own  variable needs no synchronization.
    const size_t tail = tail_.load(std::memory_order_relaxed);
    const size_t next_tail = (tail + 1) % Capacity;

    // Pairs with the consumer's release store to head_.
    // Ensures the producer sees the consumer's progress.
    const size_t head = head_.load(std::memory_order_acquire);

    if (next_tail == head) return false;
    buffer_[tail] = item;

    // Ensures the buffer write is visible to any consumer that reads this tail_.
    tail_.store(next_tail, std::memory_order_release);
    return true;
}
```

### Pop Operation

```cpp
bool pop(T& item) {

    // The consumer is the only writer to head_.
    const size_t head = head_.load(std::memory_order_relaxed);

    // Pairs with the producer's release store to tail_.
    const size_t tail = tail_.load(std::memory_order_acquire);

    if (head == tail) return false;
    item = buffer_[head];

    // Ensures the consumer's read is complete before the producer can reuse this slot.
    head_.store((head + 1) % Capacity, std::memory_order_release);
    return true;
}
```

### Why Not Sequential Consistency?

Sequential consistency (`std::memory_order_seq_cst`) provides a total order of operations across all threads. This is expensive and unnecessary here. SPSC only requires pairwise synchronization: the producer publishes to `tail_`, the consumer observes it; the consumer publishes to `head_`, the producer observes it. Acquire-release handles these two independent channels without the overhead of global ordering.

## Optimizations (SPSCQueueOpt)

### 1. Cache-Line Padding

<!-- TODO(human): What is false sharing? Why does padding head_ and tail_ to separate cache lines help throughput? Reference your benchmark results. -->

### 2. Cached Indices

<!-- TODO(human): Why does the producer cache the consumer's head? Why does the consumer cache the producer's tail? How does this reduce atomic operations? -->

### 3. Power-of-2 Capacity

<!-- TODO(human): Why is (index & (Capacity - 1)) faster than (index % Capacity)? -->

## Benchmark Results

### Throughput

<!-- TODO(human): Paste your throughput results and comment on them -->

### Latency

<!-- TODO(human): Paste your latency results and comment on them -->

## Building

```bash
mkdir build && cd build
cmake ..
make
./test_queues
./bench_queues
```

## References

<!-- TODO(human): List resources you found helpful (cppreference, papers, blog posts, etc.) -->
