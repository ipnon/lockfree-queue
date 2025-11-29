#pragma once
#include <array>
#include <cstddef>
#include <mutex>

template<typename T, size_t Capacity>
class MutexQueue {
  public:
    MutexQueue() = default;

    bool push(const T& item) {
        std::lock_guard<std::mutex> lock(mutex_);

        const size_t next_tail = (tail_ + 1) % Capacity;
        if (next_tail == head_) {
            return false;  // Queue is full
        }

        buffer_[tail_] = item;
        tail_ = next_tail;
        return true;
    }

    bool pop(T& item) {
        std::lock_guard<std::mutex> lock(mutex_);

        if (head_ == tail_) {
            return false;  // Queue is empty
        }

        item = buffer_[head_];
        head_ = (head_ + 1) % Capacity;
        return true;
    }

    size_t size() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return (tail_ - head_ + Capacity) % Capacity;
    }

    constexpr size_t capacity() const { return Capacity; }

  private:
    std::array<T, Capacity> buffer_;
    size_t head_{0};
    size_t tail_{0};
    mutable std::mutex mutex_;
};
