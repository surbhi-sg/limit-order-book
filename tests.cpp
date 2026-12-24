#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include "commands.hpp"
#include "input.hpp"
#include "order_book.hpp"
#include "tests.hpp"
using namespace std;

static void check(bool passed, const string& name) {
    cout << (passed ? "PASS: " : "FAIL: ") << name << "\n";
}

static bool isTrade(const Trade& t, int restingId, int price, int quantity) {
    return t.restingId == restingId && t.price == price && t.quantity == quantity;
}

static bool accepts(const string& text) {
    stringstream words(text);
    int value;
    return readNumber(words, value) && nothingLeft(words);
}

// Price in paise, or -1 if rejected
static int priceOf(const string& text) {
    stringstream words(text);
    int paise;
    return readPrice(words, paise) && nothingLeft(words) ? paise : -1;
}

// Each test gets its own empty book
void runTests() {
    {
        OrderBook book;
        book.addOrder({1, false, 500, 100});
        auto t = book.addOrder({2, true, 500, 100});
        check(t.size() == 1 && isTrade(t[0], 1, 500, 100) && book.isEmpty(),
              "full match");
    }
    {
        OrderBook book;
        book.addOrder({1, true, 500, 100});
        auto t = book.addOrder({2, false, 499, 60});
        check(t.size() == 1 && isTrade(t[0], 1, 500, 60) &&
              book.restingCount() == 1 && book.quantityOf(1) == 40, "partial fill");
    }
    {
        OrderBook book;
        book.addOrder({1, false, 500, 50});
        book.addOrder({2, false, 500, 50});
        auto t = book.addOrder({3, true, 500, 70});
        check(t.size() == 2 && isTrade(t[0], 1, 500, 50) &&
              isTrade(t[1], 2, 500, 20), "time priority");
    }
    {
        OrderBook book;
        book.addOrder({1, false, 501, 50});
        book.addOrder({2, false, 500, 50});
        auto t = book.addOrder({3, true, 501, 70});
        check(t.size() == 2 && isTrade(t[0], 2, 500, 50) &&
              isTrade(t[1], 1, 501, 20), "price priority");
    }
    {
        OrderBook book;
        book.addOrder({1, true, 500, 100});
        bool cancelled = book.cancelOrder(1);
        auto t = book.addOrder({2, false, 500, 100});
        check(cancelled && t.empty() && book.restingCount() == 1 &&
              book.quantityOf(2) == 100, "cancel");
    }
    {
        OrderBook book;
        book.addOrder({1, false, 500, 3});
        book.addOrder({2, false, 900, 2});
        auto t = book.addOrder({3, true, 0, 7}, true);  // market buy
        check(t.size() == 2 && isTrade(t[0], 1, 500, 3) &&
              isTrade(t[1], 2, 900, 2) && book.isEmpty(), "market order");
    }
    {
        OrderBook book;
        book.addOrder({1, false, 500, 10});
        book.addOrder({2, false, 500, 10});
        book.addOrder({3, false, 500, 10});
        bool cancelled = book.cancelOrder(2);
        auto t = book.addOrder({4, true, 500, 20});
        check(cancelled && t.size() == 2 && isTrade(t[0], 1, 500, 10) &&
              isTrade(t[1], 3, 500, 10), "cancel middle of queue");
    }
    {
        OrderBook book;
        book.addOrder({1, false, 500, 10});
        book.addOrder({2, true, 500, 10});
        check(!book.cancelOrder(1) && book.isEmpty(), "cannot cancel a filled order");
    }
    check(accepts("45") && !accepts("3.7") && !accepts("-5") &&
          !accepts("0") && !accepts("hello") && !accepts("3 hello") &&
          !accepts("9999999999"), "input checking");
    {
        OrderBook book;
        book.addOrder({1, false, 38, 5});
        auto t = book.addOrder({2, true, 45, 7}, false, TimeInForce::IOC);
        check(t.size() == 1 && isTrade(t[0], 1, 38, 5) && book.isEmpty(),
              "IOC cancels the rest");
    }
    {
        OrderBook book;
        book.addOrder({1, false, 38, 5});
        book.addOrder({2, false, 50, 5});  // too expensive to count
        auto t = book.addOrder({3, true, 45, 7}, false, TimeInForce::FOK);
        check(t.empty() && book.restingCount() == 2 &&
              book.quantityOf(1) == 5 && book.quantityOf(2) == 5,
              "FOK does nothing if it cannot fill");
    }
    {
        OrderBook book;
        book.addOrder({1, false, 38, 5});
        book.addOrder({2, false, 40, 5});
        auto t = book.addOrder({3, true, 45, 7}, false, TimeInForce::FOK);
        check(t.size() == 2 && isTrade(t[0], 1, 38, 5) &&
              isTrade(t[1], 2, 40, 2) && book.quantityOf(2) == 3,
              "FOK fills across prices");
    }
    {
        OrderBook book;
        book.addOrder({1, false, 500, 10});
        book.addOrder({2, false, 500, 10});
        book.addOrder({3, true, 500, 4});  // partial fill
        book.cancelOrder(2);               // only 6 remain
        auto tooMany = book.addOrder({4, true, 500, 7}, false, TimeInForce::FOK);
        auto exact = book.addOrder({5, true, 500, 6}, false, TimeInForce::FOK);
        check(tooMany.empty() && exact.size() == 1 &&
              isTrade(exact[0], 1, 500, 6) && book.isEmpty(),
              "level totals stay correct");
    }
    check(priceOf("499.05") == 49905 && priceOf("499.5") == 49950 &&
          priceOf("499") == 49900 && priceOf("499.005") == -1 &&
          priceOf("499.") == -1 && priceOf(".5") == -1 &&
          priceOf("0.00") == -1 && formatPrice(49905) == "499.05",
          "paise prices");
    {
        Session original;
        ostringstream quiet;
        stringstream journal;
        for (const char* line : {"SELL 499.05 5", "BUY 499 5", "BUY 499.50 3",
                                 "BUY 600 99 FOK", "CANCEL 2", "MBUY 1",
                                 "CANCEL 99", "BUY hello"})
            if (execute(original, line, quiet)) journal << line << "\n";

        Session restored;
        int applied = replay(restored, journal);
        check(applied == 6 && restored.nextId == original.nextId &&
              restored.book.restingCount() == 1 &&
              restored.book.quantityOf(1) == 1 &&
              original.book.quantityOf(1) == 1, "replay rebuilds the book");
    }
}