# Limit Order Book and Matching Engine (C++17)

A small matching engine that uses price-time priority. Built for learning.

## Features
- Limit and market orders, partial fills, cancel
- GTC, IOC (Immediate-or-Cancel) and FOK (Fill-or-Kill)
- Prices in rupees and paise, stored as integers
- Trades execute at the resting order's price
- Strict input validation
- Save and replay: the book is rebuilt from `orders.txt` on startup
- Fifteen built-in tests and a latency benchmark (mean, p50, p99, p99.9)

## Design
- `std::map` of price levels, so the best price is at one end
- `std::list` per level, so the oldest order is served first
- `std::unordered_map` from order ID to position, for fast cancel
- A running total per level, so FOK checks levels instead of every order
- Integer paise, to avoid floating-point rounding errors
- A command journal, so typed and replayed commands share the same code

## Build and run
Needs an x86 processor, because the benchmark reads the timestamp counter.
```
g++ -std=c++17 -O2 -msse2 -Wall -Wextra main.cpp commands.cpp order_book.cpp input.cpp tests.cpp benchmark.cpp -o main
./main
```

## Commands
`BUY price qty [IOC|FOK]`, `SELL price qty [IOC|FOK]`, `MBUY qty`, `MSELL qty`, `CANCEL id`, `BOOK`, `BENCH`, `EXIT`

Delete `orders.txt` to start with an empty book.

## Benchmarks
- Processor: AMD Ryzen 5 8645HS with Radeon 760M Graphics (4.30 GHz)
- RAM: 16.0 GB (15.2 GB usable)
- Compiler: MinGW GCC 6.3.0, 32-bit, `-O2 -msse2`

Two runs, measured on the in-memory engine before paise prices and replay were added. Times include about 20 ns of timer overhead.

### FOK rejection, before and after per-level totals (100 price levels at most)
| Waiting orders | p50 before | p50 after | p99 before | p99 after |
|---|---|---|---|---|
| 100 | 0.62 µs | 0.46-0.47 µs | 0.69 µs | 0.87-1.18 µs |
| 1,000 | 1.8 µs | 0.47 µs | 4.8-6.7 µs | 0.84-0.86 µs |
| 10,000 | 51-52 µs | 0.47 µs | 129-130 µs | 0.66 µs |

### Matching and cancel latency (100 to 10,000 orders)
| Operation | p50 | p99 |
|---|---|---|
| Match | 60-70 ns | 80-463 ns |
| Cancel | 100-111 ns | 321-432 ns |

### Why cancel uses an index
At 10,000 orders, an earlier mean-time benchmark measured about 10 µs per cancel by scanning and about 0.09 µs with the index.

## Limitations
- Single symbol, single thread
- The journal grows forever and is not fully crash-proof
- FOK check is still linear in the number of price levels
- p99 and p99.9 vary noticeably between runs
- Not a production trading system