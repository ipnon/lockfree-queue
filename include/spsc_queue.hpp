#pragma once
#include <atomic>
#include <array>
#include <cstddef>

template<typename T, size_t Capacity>
class SPSCQueue {
  public:
    SPSCQueue() = default;

    bool push(const T& item) {
        const size_t tail = tail_.load(std::memory_order_relaxed);
        const size_t next_tail = (tail + 1) % Capacity;
        const size_t head = head_.load(std::memory_order_acquire);

        if (next_tail == head) {
          return false;  // Queue is full
        }

        buffer_[tail] = item;
        tail_.store(next_tail, std::memory_order_release);
        return true;
    }

    bool pop(T& item) {
        const size_t head = head_.load(std::memory_order_relaxed);
        const size_t tail = tail_.load(std::memory_order_acquire);

        if (head == tail) {
            return false;  // Queue is empty
        }

        item = buffer_[head];
        head_.store((head + 1) % Capacity, std::memory_order_release);
        return true;
    }

    size_t size() const {
        const size_t tail = tail_.load(std::memory_order_acquire);
        const size_t head = head_.load(std::memory_order_acquire);
        return (tail - head + Capacity) % Capacity;
    }

    constexpr size_t capacity() const { return Capacity; }

  private:
    std::array<T, Capacity> buffer_;
    std::atomic<size_t> head_{0};  // Consumer reads from here
    std::atomic<size_t> tail_{0};  // Producer writes here
};
