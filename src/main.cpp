#include <iostream>
#include <string>
#include "helpers.hpp"
#include "cmds.hpp"




int main() {
  // Flush after every std::cout / std:cerr
  std::cout << std::unitbuf;
  std::cerr << std::unitbuf;

  // TODO: Uncomment the code below to pass the first stage
  while (true) {
    bool not_found = true;
    std::cout << "$ ";


    std::string user_input, trimmed_user_input;
    getline(std::cin, user_input);
    trimmed_user_input = trim_copy(user_input);


    if (trimmed_user_input == EXIT_CMD){
      return 0;
    }

    if (get_cmd(trimmed_user_input) == ECHO_CMD) {
      std::cout << get_args(trimmed_user_input);
      not_found = false;
    }

    if (not_found)
      std::cout << user_input << ": command not found";

    std::cout << std::endl;
  }
}

