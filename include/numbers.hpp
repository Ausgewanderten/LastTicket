#pragma once

#include <climits>
#include <istream>
#include <string>

namespace rail {

// Read one complete, nonnegative decimal token. Reading two ints directly
// would silently interpret "1+5" as two station numbers.
inline bool readNumber(std::istream& input, int& value) {
    std::string token;
    if (!(input >> token)) return false;
    int result = 0;
    for (char ch : token) {
        if (ch < '0' || ch > '9') return false;
        int digit = ch - '0';
        if (result > (INT_MAX - digit) / 10) return false;
        result = result * 10 + digit;
    }
    value = result;
    return true;
}

} // namespace rail
