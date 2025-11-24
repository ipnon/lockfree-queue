#pragma once
#include <atomic>
#include <array>
#include <cstddef>

template<typename T, size_t Capacity>
class SPSCQueue {
  public:
    SPSCQueue();

    bool push(const T& item);
    bool pop(T& item);
    constexpr size_t capacity() const { return Capacity; }

  private:
    std::array<T, Capacity> buffer_;
    std::atomic<size_t> head_{0};  // Consumer reads from here
    std::atomic<size_t> tail_{0};  // Producer writes here
};
