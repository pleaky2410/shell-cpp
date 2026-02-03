#ifndef CMDS_HPP
#define CMDS_HPP

#define ECHO_CMD "echo"
#define EXIT_CMD "exit"


// get first word
inline std::string get_cmd(std::string& s) {
    return s.substr(0, s.find(' '));
}

// get rest of the command
inline std::string get_args(std::string& s) {
    std::string res = s.substr(s.find(' ') + 1);
    trim(res);
    return res;
}

#endif