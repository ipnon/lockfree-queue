# Lock-Free SPSC Queue

A bounded, single-producer single-consumer lock-free queue implemented in C++17.

## Overview

<!-- TODO(human): 1-2 sentences describing what this project is and why lock-free matters -->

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

<!-- TODO(human): Why can't we just use regular variables? What goes wrong without atomics/ordering? -->

### Push Operation

```cpp
bool push(const T& item) {
    const size_t tail = tail_.load(std::memory_order_relaxed);
    const size_t next_tail = (tail + 1) % Capacity;
    const size_t head = head_.load(std::memory_order_acquire);

    if (next_tail == head) return false;

    buffer_[tail] = item;
    tail_.store(next_tail, std::memory_order_release);
    return true;
}
```

<!-- TODO(human): Explain each memory order choice:
- Why is tail_.load() relaxed?
- Why is head_.load() acquire?
- Why is tail_.store() release?
-->

### Pop Operation

```cpp
bool pop(T& item) {
    const size_t head = head_.load(std::memory_order_relaxed);
    const size_t tail = tail_.load(std::memory_order_acquire);

    if (head == tail) return false;

    item = buffer_[head];
    head_.store((head + 1) % Capacity, std::memory_order_release);
    return true;
}
```

<!-- TODO(human): Explain each memory order choice:
- Why is head_.load() relaxed?
- Why is tail_.load() acquire?
- Why is head_.store() release?
-->

### Why Not Sequential Consistency?

<!-- TODO(human): Why don't we need memory_order_seq_cst anywhere? What does seq_cst provide that we don't need? -->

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
