#include "../include/spsc_queue.hpp"
#include "../include/spsc_queue_opt.hpp"
#include "../include/mutex_queue.hpp"
#include <boost/lockfree/spsc_queue.hpp>
#include <chrono>
#include <thread>
#include <iostream>
#include <iomanip>

constexpr size_t QUEUE_CAPACITY = 1024;
constexpr size_t NUM_OPERATIONS = 1'000'000;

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

int main() {
    std::cout << "\n=== Queue Throughput Benchmark ===\n";
    std::cout << "Operations: " << NUM_OPERATIONS << " push + " << NUM_OPERATIONS << " pop\n";
    std::cout << "Queue capacity: " << QUEUE_CAPACITY << "\n\n";

    measure_throughput<SPSCQueue<int, QUEUE_CAPACITY>>("SPSCQueue");
    measure_throughput<SPSCQueueOpt<int, QUEUE_CAPACITY>>("SPSCQueueOpt");
    measure_throughput<MutexQueue<int, QUEUE_CAPACITY>>("MutexQueue");
    measure_throughput<boost::lockfree::spsc_queue<int, boost::lockfree::capacity<QUEUE_CAPACITY>>>("Boost.SPSC");

    std::cout << "\n";
    return 0;
}
