#include "cmds.hpp"
#include <filesystem>


void type_cmd(std::string& arg, const std::vector<std::filesystem::path>& path_env) {
    if (get_cmd_type(arg) != Command::UNKNOWN) {
        std::cout << arg << " is a shell builtin";
        return;
    }

    std::filesystem::path arg_path(arg);
    for (const std::filesystem::path& it : path_env) {
        std::filesystem::path fp = it / arg_path;
        if (is_executable(fp.string())) {
            std::cout << arg << " is " << fp.string();
            return;
        }
    }

    std::cout << arg << ": not found";
}

