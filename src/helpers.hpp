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
#include <unistd.h>
#include <sys/types.h>
#include <pwd.h>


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
inline void trim(std::string &s, bool remove_quotes = false) {
    ltrim(s);
    rtrim(s);

    if (remove_quotes && s.size() >= 2) {
        char first = s.front();
        char last = s.back();

        if ((first == '\'' and last == '\'') or (first == '\"' and last == '\"')) {
            s.erase(0, 1);
            s.pop_back();
        }
    }
}

// Trim both ends (non-modifying, returns copy)
inline std::string trim_copy(std::string s) {
    trim(s);
    return s;
}

inline bool isint(const std::string& s, int* res) {
    try {
        size_t pos;
        *res =  std::stoi(s, &pos);
        if (pos != s.size()) return false;
        return true;
    } catch (const std::invalid_argument&) {
        return false;
    } catch (const std::out_of_range&) {
        return false;
    }
}




// check if file exists and has execute permissions by owner of this process
inline bool is_executable(const std::string& path) {
    struct stat sb;
    return stat(path.c_str(), &sb) == 0 && sb.st_mode & S_IXUSR;
}


inline void all_executables_in_dir(const std::filesystem::path& dir, std::vector<std::string>& out) {
    if (!std::filesystem::exists(dir) or !std::filesystem::is_directory(dir)) {
        return;
        // std::cerr << "path: " << dir.string() << " is not directory or does not exist\n";
        // exit(-1);
    }

    for (const auto& entry: std::filesystem::directory_iterator(dir)) {
        if (is_executable(entry.path().string())) {
            out.push_back(entry.path().filename().string());
        }
    }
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

    std::vector<std::filesystem::path> res;
    res.reserve(num_paths);
    std::stringstream ss(path);
    std::string token;

    while (std::getline(ss, token, ':')) {
        if (!token.empty()) {
            res.push_back(std::filesystem::path(token));
        }
    }
    return res;
}

// Get calling process home directory
inline std::filesystem::path get_home_directory() {
    return std::getenv("HOME");
    uid_t uid = getuid();

    struct passwd* pw = getpwuid(uid);

    if (pw and pw->pw_dir)
        return std::filesystem::path(pw->pw_dir);
    return "";
}


// Search all occurences of term and replace them by replace in target string
inline void str_search_replace(std::string& target, const std::string& term, const std::string& replace) {
    if (term.empty()) return;
    auto next_occ_pos = target.find(term);
    while (next_occ_pos != std::string::npos) {
        target.replace(next_occ_pos, term.length(), replace);
        next_occ_pos += term.length();
        next_occ_pos = target.find(term, next_occ_pos);
    }
}

#endif
