#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include "benchmark.hpp"
#include "commands.hpp"
#include "input.hpp"
#include "tests.hpp"
using namespace std;

int main() {
    cout << fixed << setprecision(3);
    runTests();

    const string journalFile = "orders.txt";
    Session session;

    ifstream saved(journalFile);
    if (saved) {
        int applied = replay(session, saved);
        cout << "Restored " << applied << " saved commands\n";
        saved.close();
    }

    ofstream journal(journalFile, ios::app);  // add to the end
    if (!journal) cout << "Warning: orders will not be saved\n";

    cout << "Commands: BUY price qty [IOC|FOK] | SELL price qty [IOC|FOK]\n";
    cout << "          MBUY qty | MSELL qty | CANCEL id | BOOK | BENCH | EXIT\n";

    string line;
    while (true) {
        cout << "> ";
        if (!getline(cin, line)) break;

        stringstream words(line);
        string command;
        words >> command;

        if (command == "BOOK" && nothingLeft(words)) {
            session.book.print();
        } else if (command == "BENCH" && nothingLeft(words)) {
            runBenchmarks();
        } else if (command == "EXIT" && nothingLeft(words)) {
            break;
        } else if (execute(session, line, cout)) {
            journal << line << endl;  // endl writes it out straight away
        }
    }
    return 0;
}