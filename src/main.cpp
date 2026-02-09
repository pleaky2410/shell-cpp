#include <iostream>
#include <string>
#include <readline/readline.h>
#include "helpers.hpp"
#include "cmds.hpp"
#include "redirects.hpp"
#include "parser.hpp"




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
    // std::string cmd_str = get_cmd(trimmed_user_input);
    // std::string args = get_args(trimmed_user_input);
    // auto redirectinfo = redirect(args);

    // for now, we assume only one command
    auto command = commands.back();


    if (command.cmd_type == CommandType::EXIT) {
    // if (trimmed_user_input == EXIT_CMD){
      return 0;
    }

    // Command cmd = get_cmd_type(cmd_str);

    switch (command.cmd_type)
    {
    case CommandType::ECHO:
      std::cout << command.args << std::endl;
      break;
    
    case CommandType::PWD:
      std::cout << std::filesystem::current_path().string() << std::endl;
      break;
    
    case CommandType::CD:
      cd_cmd(command.args);
      break;
    
    case CommandType::TYPE:
      type_cmd(command.args, path_env);
      std::cout << std::endl;
      break;
    
    case CommandType::UNKNOWN: {
      auto isexec = get_executable_path(command.command, path_env);

      // this is an executable program in our PATH, let's run it
      if (isexec.first)  { 
        run_external_executable(std::filesystem::path(isexec.second), command.args);
        break;
      }


      std::cout << user_input << ": command not found" << std::endl;
      break;
    }

    default:
      break;
    }
  
    if (command.redirect.channel != NO_REDIRECT) undo_redirect(command.redirect);
    free(line);
  }
}

