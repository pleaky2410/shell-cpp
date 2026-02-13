#include "parser.hpp"
#include "helpers.hpp"
#include "trie.hpp"
#include "cmds.hpp"
#include <string_view>
#include <filesystem>
#include <fstream>
#include <string.h>
#include <readline/history.h>

#define NO_INSIDE 0
#define INSIDE_SINGLE_QUOTES 1
#define INSIDE_DOUBLE_QUOTES 2

#define SINGLE_QUOTE '\''
#define DOUBLE_QUOTE '\"'
#define BACKSLASH '\\'
#define SPACE ' '
#define TILDE '~'
#define PIPE '|'

#define ADD_IF_NOT_BUILTIN(has_added_type, cmd, c) \
    do { \
        if ((has_added_type) and (cmd).cmd_type == CommandType::UNKNOWN) { \
            add_to_command((cmd), (c), false); \
        } \
    } while(false)

static Trie autocomplete_trie{};

// get first word
std::string get_cmd(std::string& s) {
    return s.substr(0, s.find(' '));
}

// get rest of the command
std::string get_args(std::string& s) {
    std::string res(s);
    trim(res);
    auto space_pos = s.find(' ');

    if (space_pos == std::string::npos) return "";

    res = s.substr(space_pos + 1);
    trim(res);
    return res;
}


inline void add_to_command(Command& cmd, char c, bool incmd, bool newtoken=false)  {
    if (incmd) cmd.command.push_back(c);
    else if (newtoken)
        cmd.argv.emplace_back();
    else
        cmd.argv.back().push_back(c);

    // else {
    //     cmd.args.push_back(c);
    //     if (newtoken)
    //         cmd.argv.emplace_back();
    //     else
    //         cmd.argv.back().push_back(c);
    // }

}

inline void add_to_command(Command& cmd, std::string s, bool incmd, bool newtoken=false)  {
    if (incmd) cmd.command += s;
    else if (newtoken)
        cmd.argv.emplace_back();
    else
        cmd.argv.back() += s;

    // else {
    //     cmd.args.push_back(c);
    //     if (newtoken)
    //         cmd.argv.emplace_back();
    //     else
    //         cmd.argv.back().push_back(c);
    // }

}

inline char peek_next_char(const std::string::iterator& it, const std::string& iterated) {
    if (auto next = std::next(it); next != iterated.end()) {
        return *next;
    } else {
        std::cerr << "Backlash is the last char of input. Something is wrong!\n";
        exit(-1);
    }
}


std::vector<Command> parse_input(const std::string& user_input) {
    auto uinput = trim_copy(user_input);
    std::vector<Command> commands;
    Command curr_cmd;
    bool incmd = true; // are we reading the command or its args? the command is everything before the first space (or until the first quotation ends)
    int state = NO_INSIDE;
    bool escaped = false;
    char last = 'a';  // random char, only matters it is not a space or special char
    // bool has_put_type_cmd = false;
    

    for (auto it = uinput.begin(); it != uinput.end(); it++) {

        // easy rule: if inside single quotes, everything is literal (but a single quote)
        if (*it != SINGLE_QUOTE && state == INSIDE_SINGLE_QUOTES){
            add_to_command(curr_cmd, *it, incmd);
            last = *it;
            continue;
        }

        // easy rule: if character is escaped, just add it and next char is not escaped
        if (escaped) {
            add_to_command(curr_cmd, *it, incmd);
            last = *it;
            escaped = false;
            continue;
        }

        // if (!incmd and !has_put_type_cmd) {
        //     has_put_type_cmd = true;
        //     trim(curr_cmd.command);
        //     curr_cmd.cmd_type = get_cmd_type(curr_cmd.command);
        // }

        switch (*it) {
            case SPACE:
                if (state == NO_INSIDE and last != SPACE and last != PIPE){
                    incmd = false;
                    add_to_command(curr_cmd, SPACE, incmd, true);
                // if (state == NO_INSIDE){
                //     if (last != SPACE and last != PIPE)
                //         incmd = false;
                //     if (last != SPACE) add_to_command(curr_cmd, SPACE, incmd, true);
                } else if (state != NO_INSIDE)
                    add_to_command(curr_cmd, SPACE, incmd);
                break;


            case SINGLE_QUOTE:
                if (state == INSIDE_SINGLE_QUOTES)
                    state = NO_INSIDE;
                else if (state == NO_INSIDE)
                    state = INSIDE_SINGLE_QUOTES;

                if (std::next(it) == uinput.end() or (last != SINGLE_QUOTE and peek_next_char(it, uinput) != SINGLE_QUOTE))
                    add_to_command(curr_cmd, SINGLE_QUOTE, incmd);
                break;

            case DOUBLE_QUOTE:
                if (state == NO_INSIDE)
                    state = INSIDE_DOUBLE_QUOTES;
                else
                    state = NO_INSIDE; // we were inside double quotes and they were not escaped
                
                if (std::next(it) == uinput.end() or (last != DOUBLE_QUOTE and peek_next_char(it, uinput) != DOUBLE_QUOTE))
                    add_to_command(curr_cmd, DOUBLE_QUOTE, incmd);
                break;
            
            case BACKSLASH:
                if (state == NO_INSIDE) {
                    // in this case, if this character was escaped, we would not reach this part of the code, so here the character is not escaped
                    escaped = true;
                } else { // we are inside a double quotation; need to peek next char to know if this is an escape or not
                    auto nextchar = peek_next_char(it, uinput);
                    if (nextchar == DOUBLE_QUOTE || nextchar == BACKSLASH || nextchar == TILDE) {
                        escaped = true;
                    } else add_to_command(curr_cmd, BACKSLASH, incmd);
                }
                break;
            
            case TILDE: { // in this case we know that it is not escaped, so we just have to add the home directory to the command
                add_to_command(curr_cmd, get_home_directory(), incmd, false);
                // auto homedir = get_home_directory();

                // if (incmd) curr_cmd.command += homedir.string();
                // else add_to_command(curr_cmd, homedir.string(), false, )
                // // else curr_cmd.args += homedir.string();
                break;
            }

            case PIPE: 
                commands.push_back(std::move(curr_cmd));
                curr_cmd = Command();
                incmd = true;
                // has_put_type_cmd = false;
                break;



            default:
                add_to_command(curr_cmd, *it, incmd);
                break;
        }

        last = *it;
    }

    commands.push_back(std::move(curr_cmd));
    for (auto& command: commands) {
        trim(command.command);
        command.redirect = redirect(command.argv);
        command.cmd_type = get_cmd_type(command.command);
        for (auto& a: command.argv) {
            trim(a, command.cmd_type != CommandType::UNKNOWN);
        }

        // remove empty args
        command.argv.erase(std::remove_if(command.argv.begin(), command.argv.end(), [](const std::string& ss) {return ss.empty();}), command.argv.end());
    }
    return commands; // all commands are necesseraly piped, as we do not support ';' 
}


// char** custom_completion_function(const char* text, int start, int end) {
//     // static int num_tabs = 0;
//     if (start != 0 && rl_line_buffer[0] != DOUBLE_QUOTE) return nullptr; // in this case, it is a file, so we want to use filename completion (default behaviour for this function)
//     std::string_view written{rl_line_buffer, static_cast<size_t>(start)};
//     if (written.find(SPACE) != std::string_view::npos) return nullptr;


//     std::vector<std::string> res_vec;
//     std::string_view sv(text);
//     autocomplete_trie.autocomplete(sv, res_vec);
//     if (res_vec.size() == 0) {
//         rl_attempted_completion_over = 1;
//         return nullptr;
//     }
//     char** res = (char **) calloc(res_vec.size() + 1, sizeof(char*));
//     for (int i = 0; i < res_vec.size(); i++){
//         res[i] = (char*) calloc(res_vec[i].length() + 1, sizeof(char));
//         strncpy(res[i], res_vec[i].data(), res_vec[i].length());
//     }
//     return res;
// }
char* commmand_completion_generator(const char* text, int state) {
    static std::vector<std::string> res_vec;
    static int index;
    if (state == 0) {
        res_vec.clear();
        index = 0;

        std::string_view sv(text);
        autocomplete_trie.autocomplete(sv, res_vec);
        if (res_vec.size() == 0) {
            return nullptr;
        }
    }
    if (index < res_vec.size())
        return strdup(res_vec.at(index++).c_str());
    return nullptr;
}

char** custom_completion_function(const char* text, int start, int end) {
    // static int num_tabs = 0;
    if (start != 0 && rl_line_buffer[0] != DOUBLE_QUOTE) return nullptr; // in this case, it is a file, so we want to use filename completion (default behaviour for this function)
    std::string_view written{rl_line_buffer, static_cast<size_t>(start)};
    if (written.find(SPACE) != std::string_view::npos) return nullptr;

    return rl_completion_matches(text, commmand_completion_generator);
}


void initialize_readline(const EnvPath& pathenv) {
    rl_attempted_completion_function = custom_completion_function;
    using_history();
    // rl_bind_keyseq("\e[A", rl_get_previous_history);
    // rl_bind_keyseq("\e[B", rl_get_next_history);
    
    // insert in trie builtin commands
    autocomplete_trie.insert("echo");
    autocomplete_trie.insert("exit");
    autocomplete_trie.insert("pwd");
    autocomplete_trie.insert("cd");
    autocomplete_trie.insert("type");

    char* histfile = std::getenv("HISTFILE");
    if (histfile != nullptr and *histfile){
        std::filesystem::path p(histfile);
        bool read_hist = false;
        if (std::filesystem::exists(p) and std::filesystem::is_regular_file(p)) {
            std::ifstream s(p, std::ios::in);
            if (s.is_open()) {
               read_hist = true;
            }
        }

        if (read_hist) {
            int res = read_history(histfile);
            if (res != 0){
                perror("read_history");
                exit(-1);
            }
            hist_num_lines_start = history_length;
        }
    }


    std::vector<std::string> all_execs;
    for (const auto& path: pathenv) {
        all_executables_in_dir(path, all_execs);
    }

    for (const auto& exec: all_execs) {
        autocomplete_trie.insert(std::string_view(exec));
    }
}