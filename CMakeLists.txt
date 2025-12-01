cmake_minimum_required(VERSION 3.16)
project(lockfree_queue)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find Boost (for the benchmark comparison)
find_package(Boost REQUIRED)

# Include directories
include_directories(include)

# Test executable
add_executable(test_queues test/test_queues.cpp)

# Benchmark executable
add_executable(bench_queues bench/bench_queues.cpp)
target_link_libraries(bench_queues Boost::boost pthread)
