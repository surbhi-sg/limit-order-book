# Limit Order Book and Matching Engine (C++17)

A small matching engine that uses price-time priority. Built for learning.

## Features
- Limit and market orders, partial fills, cancel
- Trades execute at the resting order's price
- Strict input validation
- Nine built-in tests and a benchmark command

## Design
- `std::map` of price levels, so the best price is at one end
- `std::list` per level, so the oldest order is served first
- `std::unordered_map` from order ID to position, for fast cancel

## Build and run
```
g++ -std=c++17 -O2 -Wall -Wextra main.cpp order_book.cpp input.cpp tests.cpp benchmark.cpp -o main
./main
```

## Commands
`BUY price qty`, `SELL price qty`, `MBUY qty`, `MSELL qty`, `CANCEL id`, `BOOK`, `BENCH`, `EXIT`

## Benchmark
Mean microseconds per operation, one run, on a laptop:

| Waiting orders | Match | Cancel (scan) | Cancel (index) |
|---|---|---|---|
| 100 | 0.065 | 0.213 | 0.083 |
| 1,000 | 0.062 | 0.432 | 0.076 |
| 10,000 | 0.062 | 10.132 | 0.092 |

Scan times are averages while the book empties.

Processor -> AMD Ryzen 5 8645HS w/ Radeon 760M Graphics (4.30 GHz);
RAM -> 16.0 GB (15.2 GB usable)

## Limitations
- Single symbol, single thread, in memory only
- Whole-rupee prices
- Averages only, no p50 or p99 yet
- Not a production trading system
