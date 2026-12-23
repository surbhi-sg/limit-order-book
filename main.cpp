#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <list>
#include <map>
#include <numeric>
#include <random>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>
using namespace std;

struct Order {
    int id;
    bool isBuy;    // true = buyer, false = seller
    int price;     // limit price per share (unused for market orders)
    int quantity;  // shares still wanted
};

struct Trade {
    int incomingId;
    int restingId;
    int price;
    int quantity;
};

// price -> orders at that price, oldest first
using Book = map<int, list<Order>>;

// The "index card": where a waiting order is
struct Location {
    bool isBuy;
    int price;
    list<Order>::iterator position;
};

Book buys;   // waiting buyers
Book sells;  // waiting sellers
unordered_map<int, Location> orderIndex;  // order id -> location

vector<Trade> addOrder(Order incoming, bool isMarket = false) {
    vector<Trade> trades;
    Book& others = incoming.isBuy ? sells : buys;

    while (incoming.quantity > 0 && !others.empty()) {
        // Buyer wants the lowest sell price; seller wants the highest buy price
        auto level = incoming.isBuy ? others.begin() : prev(others.end());
        int price = level->first;

        // Only limit orders care about price
        if (!isMarket && incoming.isBuy && price > incoming.price) break;
        if (!isMarket && !incoming.isBuy && price < incoming.price) break;

        Order& resting = level->second.front();
        int traded = min(incoming.quantity, resting.quantity);
        trades.push_back({incoming.id, resting.id, price, traded});

        incoming.quantity -= traded;
        resting.quantity -= traded;
        if (resting.quantity == 0) {
            orderIndex.erase(resting.id);  // throw away its index card
            level->second.pop_front();
        }
        if (level->second.empty()) others.erase(level);
    }

    // Only limit orders wait in the book
    if (!isMarket && incoming.quantity > 0) {
        Book& own = incoming.isBuy ? buys : sells;
        list<Order>& line = own[incoming.price];
        line.push_back(incoming);
        orderIndex[incoming.id] = {incoming.isBuy, incoming.price, prev(line.end())};
    }
    return trades;
}

// Fast cancel: go straight to the order
bool cancelOrder(int id) {
    auto found = orderIndex.find(id);
    if (found == orderIndex.end()) return false;

    Location where = found->second;
    Book& book = where.isBuy ? buys : sells;
    auto level = book.find(where.price);
    level->second.erase(where.position);
    if (level->second.empty()) book.erase(level);
    orderIndex.erase(found);
    return true;
}

// Slow cancel: kept only to compare speeds
bool removeByScan(Book& book, int id) {
    for (auto level = book.begin(); level != book.end(); ++level) {
        for (auto it = level->second.begin(); it != level->second.end(); ++it) {
            if (it->id == id) {
                level->second.erase(it);
                if (level->second.empty()) book.erase(level);
                orderIndex.erase(id);
                return true;
            }
        }
    }
    return false;
}

bool cancelByScan(int id) {
    return removeByScan(buys, id) || removeByScan(sells, id);
}

void printBook() {
    cout << "--- Book ---\n";
    for (const auto& level : sells)  // lowest price first
        for (const Order& o : level.second)
            cout << "SELL #" << o.id << ": " << o.quantity << " @ " << o.price << "\n";
    for (auto level = buys.rbegin(); level != buys.rend(); ++level)  // highest first
        for (const Order& o : level->second)
            cout << "BUY  #" << o.id << ": " << o.quantity << " @ " << o.price << "\n";
}

void printTrades(const vector<Trade>& trades) {
    for (const Trade& t : trades) {
        cout << "Trade: " << t.quantity << " shares at " << t.price
             << " (order " << t.incomingId << " with order "
             << t.restingId << ")\n";
    }
}

void clearBook() {
    buys.clear();
    sells.clear();
    orderIndex.clear();
}

// ---------- Input checking ----------

// Reads the next word as a whole number above zero (up to 9 digits)
bool readNumber(stringstream& words, int& value) {
    string word;
    if (!(words >> word) || word.size() > 9) return false;
    for (char c : word)
        if (c < '0' || c > '9') return false;
    value = stoi(word);
    return value > 0;
}

// True if there is no extra text on the line
bool nothingLeft(stringstream& words) {
    string extra;
    return !(words >> extra);
}

// ---------- Tests ----------

void check(bool passed, const string& name) {
    cout << (passed ? "PASS: " : "FAIL: ") << name << "\n";
}

bool isTrade(const Trade& t, int restingId, int price, int quantity) {
    return t.restingId == restingId && t.price == price && t.quantity == quantity;
}

bool accepts(const string& text) {
    stringstream words(text);
    int value;
    return readNumber(words, value) && nothingLeft(words);
}

void runTests() {
    vector<Trade> t;

    clearBook();
    addOrder({1, false, 500, 100});
    t = addOrder({2, true, 500, 100});
    check(t.size() == 1 && isTrade(t[0], 1, 500, 100) &&
          buys.empty() && sells.empty(), "full match");

    clearBook();
    addOrder({1, true, 500, 100});
    t = addOrder({2, false, 499, 60});
    check(t.size() == 1 && isTrade(t[0], 1, 500, 60) &&
          buys.size() == 1 && buys[500].front().quantity == 40, "partial fill");

    clearBook();
    addOrder({1, false, 500, 50});
    addOrder({2, false, 500, 50});
    t = addOrder({3, true, 500, 70});
    check(t.size() == 2 && isTrade(t[0], 1, 500, 50) &&
          isTrade(t[1], 2, 500, 20), "time priority");

    clearBook();
    addOrder({1, false, 501, 50});
    addOrder({2, false, 500, 50});
    t = addOrder({3, true, 501, 70});
    check(t.size() == 2 && isTrade(t[0], 2, 500, 50) &&
          isTrade(t[1], 1, 501, 20), "price priority");

    clearBook();
    addOrder({1, true, 500, 100});
    bool cancelled = cancelOrder(1);
    t = addOrder({2, false, 500, 100});
    check(cancelled && t.empty() && sells.size() == 1, "cancel");

    clearBook();
    addOrder({1, false, 500, 3});
    addOrder({2, false, 900, 2});
    t = addOrder({3, true, 0, 7}, true);  // market buy
    check(t.size() == 2 && isTrade(t[0], 1, 500, 3) &&
          isTrade(t[1], 2, 900, 2) &&
          buys.empty() && sells.empty(), "market order");

    clearBook();
    addOrder({1, false, 500, 10});
    addOrder({2, false, 500, 10});
    addOrder({3, false, 500, 10});
    cancelled = cancelOrder(2);
    t = addOrder({4, true, 500, 20});
    check(cancelled && t.size() == 2 && isTrade(t[0], 1, 500, 10) &&
          isTrade(t[1], 3, 500, 10), "cancel middle of queue");

    clearBook();
    addOrder({1, false, 500, 10});
    addOrder({2, true, 500, 10});
    check(!cancelOrder(1) && orderIndex.empty(), "cannot cancel a filled order");

    check(accepts("45") && !accepts("3.7") && !accepts("-5") &&
          !accepts("0") && !accepts("hello") && !accepts("3 hello") &&
          !accepts("9999999999"), "input checking");

    clearBook();  // start the real session with an empty book
}

// ---------- Benchmarks ----------

const double targetMicros = 200000;  // 0.2 seconds of timed work
const int minRounds = 5;

void fillBook(int bookSize, int quantity) {
    clearBook();
    for (int i = 0; i < bookSize; i++)
        addOrder({i + 1, false, 500 + i % 100, quantity});
}

void runMatchBenchmark() {
    const int ordersPerRound = 10000;
    cout << "Matching:\n";

    for (int bookSize : {100, 1000, 10000}) {
        double micros = 0;
        long long operations = 0, filled = 0;

        for (int round = 0; round < minRounds || micros < targetMicros; round++) {
            fillBook(bookSize, 1000000);  // not timed

            auto start = chrono::steady_clock::now();
            for (int i = 0; i < ordersPerRound; i++) {
                for (const Trade& t : addOrder({bookSize + i + 1, true, 0, 1}, true))
                    filled += t.quantity;
            }
            auto end = chrono::steady_clock::now();

            micros += chrono::duration<double, micro>(end - start).count();
            operations += ordersPerRound;
        }

        cout << bookSize << " waiting orders: " << micros / operations
             << " us per order" << (filled == operations ? "" : " (MISMATCH)") << "\n";
    }
    clearBook();
}

void runCancelBenchmark() {
    cout << "Cancelling:\n";

    for (int bookSize : {100, 1000, 10000}) {
        // Same random cancel order for both methods
        vector<int> ids(bookSize);
        iota(ids.begin(), ids.end(), 1);
        mt19937 rng(42);
        shuffle(ids.begin(), ids.end(), rng);

        for (bool useIndex : {false, true}) {
            double micros = 0;
            long long operations = 0, cancelled = 0;

            for (int round = 0; round < minRounds || micros < targetMicros; round++) {
                fillBook(bookSize, 10);  // not timed

                auto start = chrono::steady_clock::now();
                for (int id : ids)
                    cancelled += useIndex ? cancelOrder(id) : cancelByScan(id);
                auto end = chrono::steady_clock::now();

                micros += chrono::duration<double, micro>(end - start).count();
                operations += bookSize;
            }

            cout << bookSize << (useIndex ? " index: " : " scan:  ")
                 << micros / operations << " us per cancel"
                 << (cancelled == operations ? "" : " (MISMATCH)") << "\n";
        }
    }
    clearBook();
}

// ---------- Main program ----------

int main() {
    cout << fixed << setprecision(3);
    runTests();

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
                printTrades(addOrder({nextId, command == "BUY", price, quantity}));
                nextId++;
            } else {
                cout << "Use: " << command << " price qty (whole numbers above 0)\n";
            }
        } else if (command == "MBUY" || command == "MSELL") {
            int quantity;
            if (readNumber(words, quantity) && nothingLeft(words)) {
                cout << "Order " << nextId << " accepted\n";
                vector<Trade> trades =
                    addOrder({nextId, command == "MBUY", 0, quantity}, true);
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
                if (cancelOrder(id)) cout << "Cancelled order " << id << "\n";
                else cout << "Order " << id << " not found\n";
            } else {
                cout << "Use: CANCEL id\n";
            }
        } else if (command == "BOOK" && nothingLeft(words)) {
            printBook();
        } else if (command == "BENCH" && nothingLeft(words)) {
            runMatchBenchmark();  // note: benchmarks empty the book
            runCancelBenchmark();
        } else if (command == "EXIT" && nothingLeft(words)) {
            break;
        } else {
            cout << "Unknown command\n";
        }
    }
    return 0;
}