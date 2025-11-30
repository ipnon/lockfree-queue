#pragma once
#include <atomic>
#include <array>
#include <cstddef>

#ifdef __APPLE__
constexpr size_t CACHE_LINE_SIZE = 128;  // M1/M2/M3 use 128-byte lines
#else
constexpr size_t CACHE_LINE_SIZE = 64;  // x86 and most ARM
#endif

template<typename T, size_t Capacity>
class SPSCQueueOpt {
    static_assert((Capacity & (Capacity - 1)) == 0, "Capacity must be power of 2");

  public:
    SPSCQueueOpt() = default;

    bool push(const T& item) {
        const size_t tail = tail_.load(std::memory_order_relaxed);

        // For power-of-2 N: value % N == value & (N-1)
        // Because (N-1) is a bitmask of all 1s that keeps only the bits < N
        const size_t next_tail = (tail + 1) & (Capacity - 1);

        // Cached head optimization
        // The consumer only advances head_. So if next_tail != cached_head_,
        // there's guaranteed room (reality is at least as good as our cache).
        // Only when next_tail == cached_head_ do we reload the atomic to check
        // if the consumer has advanced since we last cached it.
        if (next_tail == cached_head_) {
            cached_head_ = head_.load(std::memory_order_acquire);
            if (next_tail == cached_head_) {
                return false;  // Queue is actually full
            }
        }

        buffer_[tail] = item;
        tail_.store(next_tail, std::memory_order_release);
        return true;
    }

    bool pop(T& item) {
        const size_t head = head_.load(std::memory_order_relaxed);

        // Cached tail optimization
        // The producer only advances tail_. So if head != cached_tail_,
        // there's guaranteed items to pop (reality is at least as good as our cache).
        if (head == cached_tail_) {
            cached_tail_ = tail_.load(std::memory_order_acquire);
            if (head == cached_tail_) {
                return false;  // Queue is actually empty
            }
        }

        item = buffer_[head];
        head_.store((head + 1) & (Capacity - 1), std::memory_order_release);
        return true;
    }

    size_t size() const {
        const size_t tail = tail_.load(std::memory_order_acquire);
        const size_t head = head_.load(std::memory_order_acquire);
        return (tail - head + Capacity) & (Capacity - 1);
    }

    constexpr size_t capacity() const { return Capacity; }

  private:
    std::array<T, Capacity> buffer_;

    // Cache-line aligned atomics to prevent false sharing
    alignas(CACHE_LINE_SIZE) std::atomic<size_t> head_{0};
    alignas(CACHE_LINE_SIZE) std::atomic<size_t> tail_{0};

    // Cached copies - only accessed by one thread each
    alignas(CACHE_LINE_SIZE) size_t cached_head_{0};  // Producer caches consumer's head
    alignas(CACHE_LINE_SIZE) size_t cached_tail_{0};  // Consumer caches producer's tail
};
