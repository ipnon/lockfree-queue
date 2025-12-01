#include "../include/spsc_queue.hpp"
#include "../include/spsc_queue_opt.hpp"
#include "../include/mutex_queue.hpp"
#include <boost/lockfree/spsc_queue.hpp>
#include <chrono>
#include <thread>
#include <iostream>
#include <iomanip>
#include <vector>
#include <algorithm>
#include <numeric>

constexpr size_t QUEUE_CAPACITY = 1024;
constexpr size_t NUM_OPERATIONS = 1'000'000;
constexpr size_t LATENCY_SAMPLES = 100'000;

// High-resolution timing utilities
using Clock = std::chrono::high_resolution_clock;
using Duration = std::chrono::duration<double, std::nano>;

template<typename Queue>
double measure_throughput(const char* name) {
    Queue queue;

    auto start = Clock::now();

    std::thread producer([&]() {
        for (int i = 0; i < NUM_OPERATIONS; ++i) {
            while (!queue.push(i)) {}
        }
    });

    std::thread consumer([&]() {
        int val;
        for (size_t i = 0; i < NUM_OPERATIONS; ++i) {
            while (!queue.pop(val)) {}
        }
    });

    producer.join();
    consumer.join();

    auto end = Clock::now();

    double total_ns = std::chrono::duration_cast<Duration>(end - start).count();
    double ops_per_sec = (NUM_OPERATIONS * 2.0) / (total_ns / 1e9);  // push + pop = 2 ops

    std::cout << std::left << std::setw(20) << name
              << std::right << std::setw(12) << std::fixed << std::setprecision(0)
              << ops_per_sec << " ops/sec\n";

    return ops_per_sec;
}

// ============================================================================
// LATENCY BENCHMARKING
// ============================================================================

struct LatencyStats {
    double p50;
    double p99;
    double max;
};

// TODO(human): Implement this function
// Given a vector of latency samples (in nanoseconds), compute percentiles.
// Hint: What do you need to do to a vector before you can extract percentiles?
// Hint: For a sorted vector of size n, p50 is at index n/2, p99 is at index (n*99)/100
LatencyStats compute_stats(std::vector<double>& samples) {
    LatencyStats stats;

    // TODO(human): Step 1 - Prepare the samples for percentile extraction
    std::sort(samples.begin(), samples.end());
    // TODO(human): Step 2 - Extract p50, p99, and max from the samples
    size_t n = samples.size();
    stats.p50 = samples[n / 2];
    stats.p99 = samples[(n * 99) / 100];
    stats.max = samples[n - 1];

    return stats;
}

// TODO(human): Implement this function
// Measure the latency of individual push and pop operations.
// Key insight: We measure single-threaded to isolate operation cost from
// thread synchronization overhead.
template<typename Queue>
void measure_latency(const char* name) {
    Queue queue;
    std::vector<double> push_samples(LATENCY_SAMPLES);
    std::vector<double> pop_samples(LATENCY_SAMPLES);

    // TODO(human): Step 1 - Pre-fill the queue to ~50% capacity
    // Why? Think about what happens if you measure push() on a full queue
    // or pop() on an empty queue.

    // TODO(human): Step 2 - Measure push latency
    // For each sample:
    //   - You need room in the queue to push. How do you ensure that?
    //   - Record start time
    //   - Do the push
    //   - Record end time
    //   - Store the duration in push_samples[i]
    for (size_t i = 0; i < LATENCY_SAMPLES; ++i) {
        // Your timing code here
    }

    // TODO(human): Step 3 - Reset queue state for pop measurements
    // Drain and refill to ~50% capacity

    // TODO(human): Step 4 - Measure pop latency
    // For each sample:
    //   - Record start time
    //   - Do the pop
    //   - Record end time
    //   - Store the duration in pop_samples[i]
    //   - You need items in the queue for next iteration. How do you ensure that?
    for (size_t i = 0; i < LATENCY_SAMPLES; ++i) {
        // Your timing code here
    }

    // Compute and print results
    LatencyStats push_stats = compute_stats(push_samples);
    LatencyStats pop_stats = compute_stats(pop_samples);

    std::cout << std::left << std::setw(20) << name
              << "  push: p50=" << std::setw(6) << push_stats.p50
              << " p99=" << std::setw(6) << push_stats.p99
              << " max=" << std::setw(6) << push_stats.max
              << " ns\n";
    std::cout << std::left << std::setw(20) << ""
              << "  pop:  p50=" << std::setw(6) << pop_stats.p50
              << " p99=" << std::setw(6) << pop_stats.p99
              << " max=" << std::setw(6) << pop_stats.max
              << " ns\n";
}

int main() {
    std::cout << "\n=== Queue Throughput Benchmark ===\n";
    std::cout << "Operations: " << NUM_OPERATIONS << " push + " << NUM_OPERATIONS << " pop\n";
    std::cout << "Queue capacity: " << QUEUE_CAPACITY << "\n\n";

    measure_throughput<SPSCQueue<int, QUEUE_CAPACITY>>("SPSCQueue");
    measure_throughput<SPSCQueueOpt<int, QUEUE_CAPACITY>>("SPSCQueueOpt");
    measure_throughput<MutexQueue<int, QUEUE_CAPACITY>>("MutexQueue");
    measure_throughput<boost::lockfree::spsc_queue<int, boost::lockfree::capacity<QUEUE_CAPACITY>>>("Boost.SPSC");

    // TODO(human): Uncomment these once you've implemented measure_latency
    // std::cout << "\n=== Queue Latency Benchmark ===\n";
    // std::cout << "Samples: " << LATENCY_SAMPLES << " per operation\n\n";
    //
    // measure_latency<SPSCQueue<int, QUEUE_CAPACITY>>("SPSCQueue");
    // measure_latency<SPSCQueueOpt<int, QUEUE_CAPACITY>>("SPSCQueueOpt");
    // measure_latency<MutexQueue<int, QUEUE_CAPACITY>>("MutexQueue");
    //
    // Note: Boost's queue has a slightly different API. Once you get the others
    // working, you can either skip Boost or write a separate measure_latency_boost().

    std::cout << "\n";
    return 0;
}
