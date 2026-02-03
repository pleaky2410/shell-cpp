#ifndef HELPERS_HPP
#define HELPERS_HPP
#include <string>
#include <algorithm>
#include <cctype>



inline void ltrim(std::string &s) {
    s.erase(s.begin(), std::find_if(s.begin(), s.end(), [](unsigned char ch) {
        return !std::isspace(ch);
    }));
}

// Trim from right (in-place)
inline void rtrim(std::string &s) {
    s.erase(std::find_if(s.rbegin(), s.rend(), [](unsigned char ch) {
        return !std::isspace(ch);
    }).base(), s.end());
}

// Trim from both ends (in-place)
inline void trim(std::string &s) {
    ltrim(s);
    rtrim(s);
}

// Trim both ends (non-modifying, returns copy)
inline std::string trim_copy(std::string s) {
    trim(s);
    return s;
}







#endif
