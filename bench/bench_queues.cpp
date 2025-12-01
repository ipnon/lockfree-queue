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

struct LatencyStats {
    double p50;
    double p99;
    double max;
};

LatencyStats compute_stats(std::vector<double>& samples) {
    LatencyStats stats;

    // Prepare the samples for percentile extraction
    std::sort(samples.begin(), samples.end());
    
    // Extract p50, p99, and max from the samples
    size_t n = samples.size();
    stats.p50 = samples[n / 2];
    stats.p99 = samples[(n * 99) / 100];
    stats.max = samples[n - 1];

    return stats;
}

template<typename Queue>
void measure_latency(const char* name) {
    Queue queue;
    std::vector<double> push_samples(LATENCY_SAMPLES);
    std::vector<double> pop_samples(LATENCY_SAMPLES);

    // Pre-fill the queue to ~50% capacity
    for (size_t i = 0; i < QUEUE_CAPACITY / 2; ++i) {
        queue.push(static_cast<int>(i));
    }

    // Measure push latency
    for (size_t i = 0; i < LATENCY_SAMPLES; ++i) {
        int val;
        queue.pop(val);
        auto start = Clock::now();
        queue.push(static_cast<int>(i));
        auto stop = Clock::now();
        push_samples[i] = std::chrono::duration_cast<Duration>(stop - start).count();
    }

    // Reset queue state for pop measurements
    int val;
    while (queue.pop(val)) {}  // Returns false when empty

    // Measure pop latency
    for (size_t i = 0; i < LATENCY_SAMPLES; ++i) {
        auto start = Clock::now();
        int val;
        queue.pop(val);
        auto stop = Clock::now();
        pop_samples[i] = std::chrono::duration_cast<Duration>(stop - start).count();
        queue.push(static_cast<int>(i));  // Cache behavior is determined by memory address access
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

    std::cout << "\n=== Queue Latency Benchmark ===\n";
    std::cout << "Samples: " << LATENCY_SAMPLES << " per operation\n\n";
    
    measure_latency<SPSCQueue<int, QUEUE_CAPACITY>>("SPSCQueue");
    measure_latency<SPSCQueueOpt<int, QUEUE_CAPACITY>>("SPSCQueueOpt");
    measure_latency<MutexQueue<int, QUEUE_CAPACITY>>("MutexQueue");
    
    // Note: Boost's queue has a slightly different API. Once you get the others
    // working, you can either skip Boost or write a separate measure_latency_boost().

    std::cout << "\n";
    return 0;
}
