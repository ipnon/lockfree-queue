# Month 1: Modern C++ Foundations

## Objectives
- Learn RAII, references, move semantics, templates, and concurrency primitives.
- Learn memory ordering: relaxed, acquire-release, seq_cst.
- Build confidence reading/writing C++17/20 systems code.

## Readings
- A Tour of C++ (Stroustrup) — Chapters 1–12.
- CPPReference: move semantics, std::atomic, std::thread.
- Google C++ Style Guide.

## Project: Lock-Free Queue + Benchmark Suite

### Requirements
- Implement a bounded SPSC (single-producer, single-consumer) lock-free queue.
- Support push, pop, size, capacity.
- Must use std::atomic with explicit memory orders.
- Provide microbenchmarks comparing:
  - your lock-free queue
  - a mutex-protected queue
  - boost::lockfree::spsc_queue
- Provide latency and throughput measurements using std::chrono.
- Write a README explaining memory ordering choices.

### Why This Matters
- Demonstrates real systems engineering ability.
- Shows interviewers you understand memory models (rare skill → high salary).
- Directly used in GPU pipeline, dataloading, model parallel runtimes.
