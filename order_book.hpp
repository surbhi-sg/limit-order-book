#pragma once
#include <list>
#include <map>
#include <unordered_map>
#include <vector>
#include "order.hpp"

class OrderBook {
public:
    std::vector<Trade> addOrder(Order incoming, bool isMarket = false,
                                TimeInForce tif = TimeInForce::GTC);
    bool cancelOrder(int id);   // fast, uses the index
    bool cancelByScan(int id);  // slow, only for comparison
    void print() const;

    bool isEmpty() const;
    int restingCount() const;
    int quantityOf(int id) const;  // 0 if not waiting

private:
    struct Level {
        long long totalQuantity = 0;  // the number on the lid
        std::list<Order> orders;      // oldest first
    };
    using Side = std::map<int, Level>;  // price -> level

    struct Location {
        bool isBuy;
        int price;
        std::list<Order>::iterator position;
    };

    bool canFill(const Order& incoming, bool isMarket) const;
    bool removeByScan(Side& side, int id);

    Side buys;
    Side sells;
    std::unordered_map<int, Location> orderIndex;
};