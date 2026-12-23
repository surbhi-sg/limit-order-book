# Baseline (vector version)
Flags: -std=c++17 -O2
Test: 10,000 market buys of 1 share, sell side only, 100 price levels

| Resting orders | Mean time per order (us) |
|---|---|
| 100 | 0.79 |
| 1000 | 5.9 |
| 10000 | 50.0 |
Processor -> AMD Ryzen 5 8645HS w/ Radeon 760M Graphics (4.30 GHz)
RAM -> 16.0 GB (15.2 GB usable)

# std::map version (same flags and test)
| Resting orders | Mean time per order (us) |
|---|---|
| 100 | 0.40 |
| 1000 | 0.20 |
| 10000 | 0.30 |

Why: best price is at begin(), oldest order at front(), so there is no full scan.

# Repeated-round benchmark (-O2, two runs, mean us per operation)
| Waiting orders | Match | Cancel (scan) | Cancel (index) |
|---|---|---|---|
| 100 | 0.064-0.066 | 0.222-0.229 | 0.095-0.100 |
| 1000 | 0.062-0.064 | 0.444-0.464 | 0.064-0.076 |
| 10000 | 0.066 | 10.2-10.6 | 0.090-0.130 |