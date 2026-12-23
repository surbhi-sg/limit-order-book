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

static void printTrades(const vector<Trade>& trades) {
    for (const Trade& t : trades) {
        cout << "Trade: " << t.quantity << " shares at " << t.price
             << " (order " << t.incomingId << " with order "
             << t.restingId << ")\n";
    }
}

int main() {
    cout << fixed << setprecision(3);
    runTests();

    OrderBook book;
    int nextId = 1;
    string line;

    cout << "Commands: BUY price qty | SELL price qty | MBUY qty | MSELL qty\n";
    cout << "          CANCEL id | BOOK | BENCH | EXIT\n";

    while (true) {
        cout << "> ";
        if (!getline(cin, line)) break;

        stringstream words(line);
        string command;
        words >> command;

        if (command == "BUY" || command == "SELL") {
            int price, quantity;
            if (readNumber(words, price) && readNumber(words, quantity) &&
                nothingLeft(words)) {
                cout << "Order " << nextId << " accepted\n";
                printTrades(book.addOrder({nextId, command == "BUY", price, quantity}));
                nextId++;
            } else {
                cout << "Use: " << command << " price qty (whole numbers above 0)\n";
            }
        } else if (command == "MBUY" || command == "MSELL") {
            int quantity;
            if (readNumber(words, quantity) && nothingLeft(words)) {
                cout << "Order " << nextId << " accepted\n";
                vector<Trade> trades =
                    book.addOrder({nextId, command == "MBUY", 0, quantity}, true);
                printTrades(trades);

                int filled = 0;
                for (const Trade& t : trades) filled += t.quantity;
                if (filled < quantity)
                    cout << "Cancelled unfilled: " << quantity - filled << "\n";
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
            runBenchmarks();  // uses its own books, so yours is untouched
        } else if (command == "EXIT" && nothingLeft(words)) {
            break;
        } else {
            cout << "Unknown command\n";
        }
    }
    return 0;
}