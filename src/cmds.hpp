#ifndef CMDS_HPP
#define CMDS_HPP

#include "helpers.hpp"
#include <map>
#include <string>
#include <string_view>


#define EXIT_CMD "exit"
enum Command {ECHO, EXIT, TYPE, PWD, CD, UNKNOWN};

using EnvPath = std::vector<std::filesystem::path>;

const std::map<std::string_view, Command> cmds_map = {
    {"echo", ECHO},
    {"exit", EXIT},
    {"type", TYPE},
    {"pwd", PWD},
    {"cd", CD},
};


inline Command get_cmd_type(const std::string& cmd_str){
    auto it = cmds_map.find(cmd_str);
    return it == cmds_map.end() ? Command::UNKNOWN : it->second;
}


// get first word
inline std::string get_cmd(std::string& s) {
    return s.substr(0, s.find(' '));
}

// get rest of the command
inline std::string get_args(std::string& s) {
    std::string res(s);
    trim(res);
    auto space_pos = s.find(' ');

    if (space_pos == std::string::npos) return "";

    res = s.substr(space_pos + 1);
    trim(res);
    return res;
}


void type_cmd(const std::string& arg, const EnvPath& path_env);
void cd_cmd(std::string& arg);


inline std::pair<bool, std::string> get_executable_path(const std::string& exec_name, const EnvPath& path_env) {
    std::filesystem::path exec_path(exec_name);
    for (const std::filesystem::path& it : path_env) {
        std::filesystem::path fp = it / exec_path;
        auto fp_str = fp.string();
        if (is_executable(fp_str)) return {true, fp_str};
    }

    return {false, ""};
}

void run_external_executable(const std::filesystem::path& exec_path, const std::string& args);


#endif