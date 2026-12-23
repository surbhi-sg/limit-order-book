#pragma once

// What to do with quantity that can't trade right away
enum class TimeInForce { GTC, IOC, FOK };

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