#include <algorithm>
#include <iostream>
#include <iterator>
#include "input.hpp"
#include "order_book.hpp"
using namespace std;

// Reads level totals only, starting from the best price
bool OrderBook::canFill(const Order& incoming, bool isMarket) const {
    long long available = 0;

    if (incoming.isBuy) {
        for (auto level = sells.begin(); level != sells.end(); ++level) {
            if (!isMarket && level->first > incoming.price) break;
            available += level->second.totalQuantity;
            if (available >= incoming.quantity) return true;
        }
    } else {
        for (auto level = buys.rbegin(); level != buys.rend(); ++level) {
            if (!isMarket && level->first < incoming.price) break;
            available += level->second.totalQuantity;
            if (available >= incoming.quantity) return true;
        }
    }
    return false;
}

vector<Trade> OrderBook::addOrder(Order incoming, bool isMarket, TimeInForce tif) {
    vector<Trade> trades;
    if (tif == TimeInForce::FOK && !canFill(incoming, isMarket)) return trades;

    Side& others = incoming.isBuy ? sells : buys;

    while (incoming.quantity > 0 && !others.empty()) {
        // Buyer wants the lowest sell price; seller wants the highest buy price
        auto level = incoming.isBuy ? others.begin() : prev(others.end());
        int price = level->first;

        if (!isMarket && incoming.isBuy && price > incoming.price) break;
        if (!isMarket && !incoming.isBuy && price < incoming.price) break;

        Order& resting = level->second.orders.front();
        int traded = min(incoming.quantity, resting.quantity);
        trades.push_back({incoming.id, resting.id, price, traded});

        incoming.quantity -= traded;
        resting.quantity -= traded;
        level->second.totalQuantity -= traded;
        if (resting.quantity == 0) {
            orderIndex.erase(resting.id);
            level->second.orders.pop_front();
        }
        if (level->second.orders.empty()) others.erase(level);
    }

    // Only GTC limit orders wait in the book
    if (!isMarket && tif == TimeInForce::GTC && incoming.quantity > 0) {
        Side& own = incoming.isBuy ? buys : sells;
        Level& level = own[incoming.price];
        level.totalQuantity += incoming.quantity;
        level.orders.push_back(incoming);
        orderIndex[incoming.id] = {incoming.isBuy, incoming.price,
                                   prev(level.orders.end())};
    }
    return trades;
}

bool OrderBook::cancelOrder(int id) {
    auto found = orderIndex.find(id);
    if (found == orderIndex.end()) return false;

    Location where = found->second;
    Side& side = where.isBuy ? buys : sells;
    auto level = side.find(where.price);
    level->second.totalQuantity -= where.position->quantity;
    level->second.orders.erase(where.position);
    if (level->second.orders.empty()) side.erase(level);
    orderIndex.erase(found);
    return true;
}

bool OrderBook::removeByScan(Side& side, int id) {
    for (auto level = side.begin(); level != side.end(); ++level) {
        list<Order>& orders = level->second.orders;
        for (auto it = orders.begin(); it != orders.end(); ++it) {
            if (it->id == id) {
                level->second.totalQuantity -= it->quantity;
                orders.erase(it);
                if (orders.empty()) side.erase(level);
                orderIndex.erase(id);
                return true;
            }
        }
    }
    return false;
}

bool OrderBook::cancelByScan(int id) {
    return removeByScan(buys, id) || removeByScan(sells, id);
}

void OrderBook::print() const {
    cout << "--- Book ---\n";
    for (const auto& level : sells)  // lowest price first
        for (const Order& o : level.second.orders)
            cout << "SELL #" << o.id << ": " << o.quantity << " @ "
                 << formatPrice(o.price) << "\n";
    for (auto level = buys.rbegin(); level != buys.rend(); ++level)  // highest first
        for (const Order& o : level->second.orders)
            cout << "BUY  #" << o.id << ": " << o.quantity << " @ "
                 << formatPrice(o.price) << "\n";
}

bool OrderBook::isEmpty() const {
    return buys.empty() && sells.empty();
}

int OrderBook::restingCount() const {
    return (int)orderIndex.size();
}

int OrderBook::quantityOf(int id) const {
    auto found = orderIndex.find(id);
    return found == orderIndex.end() ? 0 : found->second.position->quantity;
}