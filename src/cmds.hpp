#ifndef CMDS_HPP
#define CMDS_HPP

#include "helpers.hpp"
#include <map>
#include <string>
#include <string_view>


#define EXIT_CMD "exit"
enum Command {ECHO, EXIT, TYPE, UNKNOWN};

const std::map<std::string_view, Command> cmds_map = {
    {"echo", ECHO},
    {"exit", EXIT},
    {"type", TYPE},
};


inline Command get_cmd_type(std::string& cmd_str){
    auto it = cmds_map.find(cmd_str);
    return it == cmds_map.end() ? Command::UNKNOWN : it->second;
}


// get first word
inline std::string get_cmd(std::string& s) {
    return s.substr(0, s.find(' '));
}

// get rest of the command
inline std::string get_args(std::string& s) {
    std::string res = s.substr(s.find(' ') + 1);
    trim(res);
    return res;
}

inline void type_cmd(std::string& arg) {
    if (get_cmd_type(arg) != Command::UNKNOWN)
        std::cout << arg << " is a shell builtin";
    else
        std::cout << arg << ": not found";
}

#endif