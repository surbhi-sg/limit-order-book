#include <sstream>
#include <vector>
#include "commands.hpp"
#include "input.hpp"
using namespace std;

static void printResult(const vector<Trade>& trades, int wanted, bool canRest,
                        ostream& out) {
    int filled = 0;
    for (const Trade& t : trades) {
        out << "Trade: " << t.quantity << " shares at " << formatPrice(t.price)
            << " (order " << t.incomingId << " with order "
            << t.restingId << ")\n";
        filled += t.quantity;
    }
    if (!canRest && filled < wanted)
        out << "Cancelled unfilled: " << wanted - filled << "\n";
}

bool execute(Session& session, const string& line, ostream& out) {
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
        if (!valid || !nothingLeft(words)) {
            out << "Use: " << command << " price qty [IOC|FOK]\n";
            return false;
        }

        int id = session.nextId++;
        out << "Order " << id << " accepted\n";
        auto trades = session.book.addOrder(
            {id, command == "BUY", price, quantity}, false, tif);
        printResult(trades, quantity, tif == TimeInForce::GTC, out);
        return true;
    }

    if (command == "MBUY" || command == "MSELL") {
        int quantity;
        if (!readNumber(words, quantity) || !nothingLeft(words)) {
            out << "Use: " << command << " qty (a whole number above 0)\n";
            return false;
        }

        int id = session.nextId++;
        out << "Order " << id << " accepted\n";
        auto trades = session.book.addOrder(
            {id, command == "MBUY", 0, quantity}, true);
        printResult(trades, quantity, false, out);
        return true;
    }

    if (command == "CANCEL") {
        int id;
        if (!readNumber(words, id) || !nothingLeft(words)) {
            out << "Use: CANCEL id\n";
            return false;
        }
        if (!session.book.cancelOrder(id)) {
            out << "Order " << id << " not found\n";
            return false;
        }
        out << "Cancelled order " << id << "\n";
        return true;
    }

    out << "Unknown command\n";
    return false;
}

int replay(Session& session, istream& in) {
    ostringstream quiet;  // swallows the messages
    string line;
    int applied = 0;
    while (getline(in, line))
        if (execute(session, line, quiet)) applied++;
    return applied;
}