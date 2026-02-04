#include <iostream>
#include <string>
#include "helpers.hpp"
#include "cmds.hpp"




int main() {
  // Flush after every std::cout / std:cerr
  std::cout << std::unitbuf;
  std::cerr << std::unitbuf;

  // parse PATH env
  const auto path_env = parse_path_env();

  // TODO: Uncomment the code below to pass the first stage
  while (true) {
    std::cout << "$ ";


    std::string user_input, trimmed_user_input;
    getline(std::cin, user_input);
    trimmed_user_input = trim_copy(user_input);


    if (trimmed_user_input == EXIT_CMD){
      return 0;
    }

    std::string cmd_str = get_cmd(trimmed_user_input);
    std::string args = get_args(trimmed_user_input);
    Command cmd = get_cmd_type(cmd_str);

    switch (cmd)
    {
    case Command::ECHO:
      /* code */
      std::cout << args;
      break;
    
    case Command::TYPE:
      type_cmd(args, path_env);
      break;
    
    case Command::UNKNOWN:
      std::cout << user_input << ": command not found";
      break;

    default:
      break;
    }
    std::cout << std::endl;
  }
}

