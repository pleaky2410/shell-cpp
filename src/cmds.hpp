#ifndef CMDS_HPP
#define CMDS_HPP

#include "helpers.hpp"
#include <map>
#include <string>
#include <string_view>


#define EXIT_CMD "exit"

using EnvPath = std::vector<std::filesystem::path>;


extern int hist_num_lines_start; // how many lines of history already existed on startup


void type_cmd(const std::string& arg, const EnvPath& path_env);
void cd_cmd(std::string& arg);
void history_cmd(std::vector<std::string>& argv);
void exit_cmd();


inline std::pair<bool, std::string> get_executable_path(const std::string& exec_name, const EnvPath& path_env) {
    std::filesystem::path exec_path(exec_name);
    for (const std::filesystem::path& it : path_env) {
        std::filesystem::path fp = it / exec_path;
        auto fp_str = fp.string();
        if (is_executable(fp_str)) return {true, fp_str};
    }

    return {false, ""};
}

void run_external_executable(const std::filesystem::path& exec_path, std::vector<std::string>& argv, bool exec_same_proc);


#endif