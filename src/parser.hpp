#ifndef PARSER_HPP
#define PARSER_HPP

#include <string>
#include "redirects.hpp"
#include "cmds.hpp"
#include <map>
#include <vector>
#include <readline/readline.h>

enum CommandType {ECHO, EXIT, TYPE, PWD, CD, HISTORY, UNKNOWN};

const std::map<std::string_view, CommandType> cmds_map = {
    {"echo", ECHO},
    {"exit", EXIT},
    {"type", TYPE},
    {"pwd", PWD},
    {"cd", CD},
    {"history", HISTORY},
};


inline CommandType get_cmd_type(const std::string& cmd_str){
    auto it = cmds_map.find(cmd_str);
    return it == cmds_map.end() ? CommandType::UNKNOWN : it->second;
}

class Command {
    public:
        std::string command;
        // std::string args;
        std::vector<std::string> argv;
        RedirectInfo redirect;
        CommandType cmd_type;
};

std::string get_cmd(std::string& s);
std::string get_args(std::string& s);

#define IS_CMD_BUILTIN(cmd) ((cmd.cmd_type) != CommandType::UNKNOWN)

std::vector<Command> parse_input(const std::string& user_input);

void initialize_readline(const EnvPath& pathenv);


#endif