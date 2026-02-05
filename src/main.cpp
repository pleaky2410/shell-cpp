#include <iostream>
#include <string>
#include "helpers.hpp"
#include "cmds.hpp"
#include "redirects.hpp"




int main() {
  // Flush after every std::cout / std:cerr
  std::cout << std::unitbuf;
  std::cerr << std::unitbuf;

  // parse PATH env
  const auto path_env = parse_path_env();
  while (true) {
    std::cout << "$ ";


    std::string user_input, trimmed_user_input;
    getline(std::cin, user_input);
    trimmed_user_input = trim_copy(user_input);
    std::string cmd_str = get_cmd(trimmed_user_input);
    std::string args = get_args(trimmed_user_input);
    auto redirectinfo = redirect(args);


    if (trimmed_user_input == EXIT_CMD){
      return 0;
    }

    Command cmd = get_cmd_type(cmd_str);

    switch (cmd)
    {
    case Command::ECHO:
      std::cout << args << std::endl;
      break;
    
    case Command::PWD:
      std::cout << std::filesystem::current_path().string() << std::endl;
      break;
    
    case Command::CD:
      cd_cmd(args);
      break;
    
    case Command::TYPE:
      type_cmd(args, path_env);
      std::cout << std::endl;
      break;
    
    case Command::UNKNOWN: {
      auto isexec = get_executable_path(cmd_str, path_env);

      // this is an executable program in our PATH, let's run it
      if (isexec.first)  { 
        run_external_executable(std::filesystem::path(isexec.second), args);
        break;
      }


      std::cout << user_input << ": command not found" << std::endl;
      break;
    }

    default:
      break;
    }
  
    if (redirectinfo.channel != NO_REDIRECT) undo_redirect(redirectinfo);
    
  }
}

