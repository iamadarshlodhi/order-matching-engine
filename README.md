# Order Matching Engine

A single-threaded, in-memory order matching engine in C++17 using price-time priority.

## Features
- Limit orders, market orders and cancellation, with partial fills
- Text command input with validation
- Unit tests, a randomised invariant test, and CI with AddressSanitizer and UBSan

## Design
| Part | Structure | Why |
|---|---|---|
| Price levels | `std::pmr::map` per side | Sorted, best price first; O(log P) to add a level |
| Orders at a price | `std::pmr::list` | Arrival order; O(1) removal given an iterator |
| Order lookup | `std::pmr::unordered_map` | Finds an order to cancel in O(1) on average |

Cancel costs O(log P) to find the price level, then O(1) to remove the order.
Prices are integers (paise) to avoid floating-point comparison errors.

## Build, test, run
```bash
cmake -S . -B build          # on Windows with MinGW add: -G "MinGW Makefiles"
cmake --build build
ctest --test-dir build --output-on-failure
./build/engine sample.txt
./build/engine_bench heap
./build/engine_bench pool
```

## Benchmark
1,000,000 generated actions (about 70% limit, 10% market, 20% cancel), seed 42, Release build.
Latency comes from a separate run and includes the cost of reading the clock.

Machine: TODO (CPU, RAM, OS, compiler)

| Memory | Orders/s | p50 | p99 |
|---|---|---|---|
| Heap (`new`/`delete`) | TODO | TODO | TODO |
| Pool (`unsynchronized_pool_resource`) | TODO | TODO | TODO |

## Limits
- Single-threaded, one instrument, no networking or persistence
- Every used order ID is kept in memory to reject duplicates
