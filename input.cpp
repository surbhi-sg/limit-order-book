#include <string>
#include "input.hpp"
using namespace std;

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