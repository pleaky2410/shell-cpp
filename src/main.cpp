#include <iostream>
#include <string>
#include <readline/readline.h>
#include <readline/history.h>
#include "cmds.hpp"
#include "redirects.hpp"
#include "launcher.hpp"
#include "parser.hpp"
#include "helpers.hpp"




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
    if (*line) add_history(line);


    std::string user_input(line), trimmed_user_input;
    // getline(std::cin, user_input);
    trimmed_user_input = trim_copy(user_input);
    std::vector<Command> commands = parse_input(trimmed_user_input);

    if (commands.size() == 1) {
      auto& cmd = commands.front();
      parse_command(cmd, path_env, false);
    } else {
      launch_commands(commands, path_env);
    }

    free(line);
  }
}
