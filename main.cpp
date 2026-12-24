#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include "benchmark.hpp"
#include "input.hpp"
#include "order_book.hpp"
#include "tests.hpp"
using namespace std;

static void printResult(const vector<Trade>& trades, int wanted, bool canRest) {
    int filled = 0;
    for (const Trade& t : trades) {
        cout << "Trade: " << t.quantity << " shares at " << formatPrice(t.price)
             << " (order " << t.incomingId << " with order "
             << t.restingId << ")\n";
        filled += t.quantity;
    }
    if (!canRest && filled < wanted)
        cout << "Cancelled unfilled: " << wanted - filled << "\n";
}

int main() {
    cout << fixed << setprecision(3);
    runTests();

    OrderBook book;
    int nextId = 1;
    string line;

    cout << "Commands: BUY price qty [IOC|FOK] | SELL price qty [IOC|FOK]\n";
    cout << "          MBUY qty | MSELL qty | CANCEL id | BOOK | BENCH | EXIT\n";

    while (true) {
        cout << "> ";
        if (!getline(cin, line)) break;

        stringstream words(line);
        string command;
        words >> command;

        if (command == "BUY" || command == "SELL") {
            int price, quantity;
            TimeInForce tif = TimeInForce::GTC;
            bool valid = readPrice(words, price) && readNumber(words, quantity);

            string option;
            if (valid && words >> option) {
                if (option == "IOC") tif = TimeInForce::IOC;
                else if (option == "FOK") tif = TimeInForce::FOK;
                else valid = false;
            }

            if (valid && nothingLeft(words)) {
                cout << "Order " << nextId << " accepted\n";
                auto trades = book.addOrder(
                    {nextId, command == "BUY", price, quantity}, false, tif);
                printResult(trades, quantity, tif == TimeInForce::GTC);
                nextId++;
            } else {
                cout << "Use: " << command << " price qty [IOC|FOK]\n";
            }
        } else if (command == "MBUY" || command == "MSELL") {
            int quantity;
            if (readNumber(words, quantity) && nothingLeft(words)) {
                cout << "Order " << nextId << " accepted\n";
                auto trades =
                    book.addOrder({nextId, command == "MBUY", 0, quantity}, true);
                printResult(trades, quantity, false);
                nextId++;
            } else {
                cout << "Use: " << command << " qty (a whole number above 0)\n";
            }
        } else if (command == "CANCEL") {
            int id;
            if (readNumber(words, id) && nothingLeft(words)) {
                if (book.cancelOrder(id)) cout << "Cancelled order " << id << "\n";
                else cout << "Order " << id << " not found\n";
            } else {
                cout << "Use: CANCEL id\n";
            }
        } else if (command == "BOOK" && nothingLeft(words)) {
            book.print();
        } else if (command == "BENCH" && nothingLeft(words)) {
            runBenchmarks();
        } else if (command == "EXIT" && nothingLeft(words)) {
            break;
        } else {
            cout << "Unknown command\n";
        }
    }
    return 0;
}