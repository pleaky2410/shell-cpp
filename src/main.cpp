#include <iostream>
#include <string>
#include <readline/readline.h>
#include "helpers.hpp"
#include "cmds.hpp"
#include "redirects.hpp"
#include "parser.hpp"
#include "launcher.hpp"




int main() {
  // Flush after every std::cout / std:cerr
  std::cout << std::unitbuf;
  std::cerr << std::unitbuf;


  // parse PATH env
  const auto path_env = parse_path_env();
  initialize_readline(path_env);
  while (true) {
    char* line = readline("$ ");
    if (!line) continue;


    std::string user_input(line), trimmed_user_input;
    // getline(std::cin, user_input);
    trimmed_user_input = trim_copy(user_input);
    std::vector<Command> commands = parse_input(trimmed_user_input);

    if (commands.size() == 1) {
      auto& cmd = commands.front();
      bool needs_space = parse_command(cmd, path_env, false);
      if (needs_space) std::cout << std::endl;
    } else {
      launch_commands(commands, path_env);
    }

    free(line);
  }
}
