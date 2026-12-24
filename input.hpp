#pragma once
#include <sstream>
#include <string>

bool readNumber(std::stringstream& words, int& value);  // whole number above 0
bool readPrice(std::stringstream& words, int& paise);   // e.g. 499.05 -> 49905
bool nothingLeft(std::stringstream& words);
std::string formatPrice(int paise);                     // 49905 -> "499.05"