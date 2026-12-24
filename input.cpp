#include <string>
#include "input.hpp"
using namespace std;

static bool allDigits(const string& text, size_t maxLength) {
    if (text.empty() || text.size() > maxLength) return false;
    for (char c : text)
        if (c < '0' || c > '9') return false;
    return true;
}

bool readNumber(stringstream& words, int& value) {
    string word;
    if (!(words >> word) || !allDigits(word, 9)) return false;
    value = stoi(word);
    return value > 0;
}

// Up to 7 digits of rupees, then optionally a dot and 1 or 2 digits
bool readPrice(stringstream& words, int& paise) {
    string word;
    if (!(words >> word)) return false;

    size_t dot = word.find('.');
    string rupees = word.substr(0, dot);
    string fraction = "00";

    if (dot != string::npos) {
        fraction = word.substr(dot + 1);
        if (!allDigits(fraction, 2)) return false;
        if (fraction.size() == 1) fraction += "0";  // .5 means 50 paise
    }
    if (!allDigits(rupees, 7)) return false;

    paise = stoi(rupees) * 100 + stoi(fraction);
    return paise > 0;
}

bool nothingLeft(stringstream& words) {
    string extra;
    return !(words >> extra);
}

string formatPrice(int paise) {
    int rest = paise % 100;
    return to_string(paise / 100) + (rest < 10 ? ".0" : ".") + to_string(rest);
}