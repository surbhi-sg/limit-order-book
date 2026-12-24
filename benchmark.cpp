#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <random>
#include <string>
#include <vector>
#include <x86intrin.h>
#include "benchmark.hpp"
#include "order_book.hpp"
using namespace std;

// Read the processor's tick counter; the fences limit instruction reordering
static uint64_t ticks() {
    _mm_lfence();
    uint64_t t = __rdtsc();
    _mm_lfence();
    return t;
}

// Compare ticks with the normal clock for 0.2 seconds
static double ticksPerNano() {
    auto start = chrono::steady_clock::now();
    uint64_t first = ticks();
    while (chrono::steady_clock::now() - start < chrono::milliseconds(200)) {}
    uint64_t last = ticks();
    auto end = chrono::steady_clock::now();
    return (last - first) / chrono::duration<double, nano>(end - start).count();
}

static void report(const string& name, vector<uint64_t>& samples, double perNano) {
    sort(samples.begin(), samples.end());
    auto percentile = [&](double p) {
        return samples[(size_t)(p * (samples.size() - 1))] / perNano;
    };
    double mean = accumulate(samples.begin(), samples.end(), 0.0)
                  / samples.size() / perNano;

    cout << left << setw(22) << name << right
         << " mean " << setw(9) << mean
         << " | p50 " << setw(9) << percentile(0.50)
         << " | p99 " << setw(9) << percentile(0.99)
         << " | p99.9 " << setw(9) << percentile(0.999) << " ns\n";
}

static void fillBook(OrderBook& book, int bookSize, int quantity) {
    for (int i = 0; i < bookSize; i++)
        book.addOrder({i + 1, false, 500 + i % 100, quantity});
}

static void benchTimer(double perNano) {
    vector<uint64_t> samples(100000);
    for (auto& s : samples) {
        uint64_t start = ticks();
        s = ticks() - start;
    }
    report("timer overhead", samples, perNano);
}

static void benchMatch(int bookSize, double perNano) {
    OrderBook book;
    fillBook(book, bookSize, 1000000);
    vector<uint64_t> samples(100000);
    int filled = 0;

    for (int i = 0; i < (int)samples.size(); i++) {
        uint64_t start = ticks();
        auto trades = book.addOrder({bookSize + i + 1, true, 0, 1}, true);
        samples[i] = ticks() - start;
        filled += (int)trades.size();
    }
    report("match " + to_string(bookSize), samples, perNano);
    if (filled != (int)samples.size()) cout << "MISMATCH in match\n";
}

static void benchCancel(int bookSize, double perNano) {
    vector<int> ids(bookSize);
    iota(ids.begin(), ids.end(), 1);
    mt19937 rng(42);
    shuffle(ids.begin(), ids.end(), rng);

    vector<uint64_t> samples;
    samples.reserve(100000 + bookSize);
    int failed = 0;

    while (samples.size() < 100000) {
        OrderBook book;
        fillBook(book, bookSize, 10);  // not timed
        for (int id : ids) {
            uint64_t start = ticks();
            bool ok = book.cancelOrder(id);
            samples.push_back(ticks() - start);
            if (!ok) failed++;
        }
    }
    report("cancel " + to_string(bookSize), samples, perNano);
    if (failed) cout << "MISMATCH in cancel\n";
}

// Worst case: ask for one share more than exists, so every seller is checked
static void benchFok(int bookSize, double perNano) {
    OrderBook book;
    fillBook(book, bookSize, 10);
    vector<uint64_t> samples(10000);
    int traded = 0;

    for (int i = 0; i < (int)samples.size(); i++) {
        uint64_t start = ticks();
        auto trades = book.addOrder({bookSize + i + 1, true, 1000, bookSize * 10 + 1},
                                    false, TimeInForce::FOK);
        samples[i] = ticks() - start;
        traded += (int)trades.size();
    }
    report("FOK reject " + to_string(bookSize), samples, perNano);
    if (traded) cout << "MISMATCH in FOK\n";
}

void runBenchmarks() {
    double perNano = ticksPerNano();
    benchTimer(perNano);
    for (int size : {100, 1000, 10000}) benchMatch(size, perNano);
    for (int size : {100, 1000, 10000}) benchCancel(size, perNano);
    for (int size : {100, 1000, 10000}) benchFok(size, perNano);
}