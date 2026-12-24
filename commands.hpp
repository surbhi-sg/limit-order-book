#pragma once
#include <iostream>
#include <string>
#include "order_book.hpp"

struct Session {
    OrderBook book;
    int nextId = 1;
};

// Runs one command. True if it was a valid order or a successful cancel.
bool execute(Session& session, const std::string& line, std::ostream& out);

// Quietly re-runs saved commands. Returns how many were applied.
int replay(Session& session, std::istream& in);