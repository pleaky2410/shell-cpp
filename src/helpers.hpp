#ifndef HELPERS_HPP
#define HELPERS_HPP
#include <string>
#include <algorithm>
#include <cctype>
#include <sys/stat.h>
#include <vector>
#include <cstdlib>
#include <sstream>
#include <iostream>
#include <filesystem>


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




// check if file exists and has execute permissions by owner of this process
inline bool is_executable(const std::string& path) {
    struct stat sb;
    return stat(path.c_str(), &sb) == 0 && sb.st_mode & S_IXUSR;
}




// IMPORTANT: assumes path has been trimmed already
inline std::vector<std::filesystem::path> parse_path_env() {
    const char* path_cstr = std::getenv("PATH");
    std::string path;

    if (path_cstr != nullptr) {
        path = std::string(path_cstr);
    } else {
        std::cerr << "PATH env var not found";
        return {};
    }

    int num_paths = std::count(path.begin(), path.end(), ':') + 1;
    std::vector<std::filesystem::path> res(num_paths);
    std::stringstream ss(path);
    std::string token;

    while (std::getline(ss, token, ':')) {
        if (!token.empty()) {
            res.push_back(std::filesystem::path(token));
        }
    }
    return res;
}

#endif
