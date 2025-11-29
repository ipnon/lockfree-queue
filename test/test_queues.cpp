#include "../include/spsc_queue.hpp"
#include "../include/mutex_queue.hpp"
#include <cassert>
#include <iostream>

template<typename Queue>
void test_basic_operations(const char* name) {
    Queue q;

    // Test push and pop
    assert(q.push(1));
    assert(q.push(2));
    assert(q.push(3));
    assert(q.size() == 3);

    int val;
    assert(q.pop(val) && val == 1);
    assert(q.pop(val) && val == 2);
    assert(q.pop(val) && val == 3);
    assert(q.size() == 0);

    // Test empty pop
    assert(!q.pop(val));

    // Test fill to capacity
    for (int i = 0; i < static_cast<int>(q.capacity()) - 1; ++i) {
        assert(q.push(i));
    }
    assert(!q.push(999));  // Should fail - queue full

    std::cout << name << ": All tests passed!\n";
}

int main() {
    test_basic_operations<SPSCQueue<int, 16>>("SPSCQueue");
    test_basic_operations<MutexQueue<int, 16>>("MutexQueue");

    std::cout << "\nAll queue tests passed!\n";
    return 0;
}
