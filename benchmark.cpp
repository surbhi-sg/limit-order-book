#include <algorithm>
#include <chrono>
#include <iostream>
#include <numeric>
#include <random>
#include <vector>
#include "benchmark.hpp"
#include "order_book.hpp"
using namespace std;

static const double targetMicros = 200000;  // 0.2 seconds of timed work
static const int minRounds = 5;

static void fillBook(OrderBook& book, int bookSize, int quantity) {
    for (int i = 0; i < bookSize; i++)
        book.addOrder({i + 1, false, 500 + i % 100, quantity});
}

static void runMatchBenchmark() {
    const int ordersPerRound = 10000;
    cout << "Matching:\n";

    for (int bookSize : {100, 1000, 10000}) {
        double micros = 0;
        long long operations = 0, filled = 0;

        for (int round = 0; round < minRounds || micros < targetMicros; round++) {
            OrderBook book;
            fillBook(book, bookSize, 1000000);  // not timed

            auto start = chrono::steady_clock::now();
            for (int i = 0; i < ordersPerRound; i++) {
                for (const Trade& t : book.addOrder({bookSize + i + 1, true, 0, 1}, true))
                    filled += t.quantity;
            }
            auto end = chrono::steady_clock::now();

            micros += chrono::duration<double, micro>(end - start).count();
            operations += ordersPerRound;
        }

        cout << bookSize << " waiting orders: " << micros / operations
             << " us per order" << (filled == operations ? "" : " (MISMATCH)") << "\n";
    }
}

static void runCancelBenchmark() {
    cout << "Cancelling:\n";

    for (int bookSize : {100, 1000, 10000}) {
        vector<int> ids(bookSize);
        iota(ids.begin(), ids.end(), 1);
        mt19937 rng(42);
        shuffle(ids.begin(), ids.end(), rng);

        for (bool useIndex : {false, true}) {
            double micros = 0;
            long long operations = 0, cancelled = 0;

            for (int round = 0; round < minRounds || micros < targetMicros; round++) {
                OrderBook book;
                fillBook(book, bookSize, 10);  // not timed

                auto start = chrono::steady_clock::now();
                for (int id : ids)
                    cancelled += useIndex ? book.cancelOrder(id) : book.cancelByScan(id);
                auto end = chrono::steady_clock::now();

                micros += chrono::duration<double, micro>(end - start).count();
                operations += bookSize;
            }

            cout << bookSize << (useIndex ? " index: " : " scan:  ")
                 << micros / operations << " us per cancel"
                 << (cancelled == operations ? "" : " (MISMATCH)") << "\n";
        }
    }
}

void runBenchmarks() {
    runMatchBenchmark();
    runCancelBenchmark();
}