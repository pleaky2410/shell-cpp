#ifndef LAUNCHER_HPP
#define LAUNCHER_HPP

#include "parser.hpp"
#include "cmds.hpp"
#include <vector>



void launch_commands(std::vector<Command>& commands, const EnvPath& path_env);
void parse_command(Command& command, const EnvPath& path_env, bool extern_exec_same_proc, bool redirect = true);

#endif