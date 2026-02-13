#include "cmds.hpp"
#include "parser.hpp"
#include <filesystem>
#include <spawn.h>
#include <sys/wait.h>
#include <sstream>
#include <readline/history.h>


int hist_num_lines_start = 0;

void type_cmd(const std::string& arg, const EnvPath& path_env) {
    if (get_cmd_type(arg) != CommandType::UNKNOWN) {
        std::cout << arg << " is a shell builtin";
        return;
    }

    auto res = get_executable_path(arg, path_env);
    // if exists and is executable
    if (res.first) {
            std::cout << arg << " is " << res.second;
            return;
    }

    std::cout << arg << ": not found";
}


void run_external_executable(const std::filesystem::path& exec_path, std::vector<std::string>& argv, bool exec_same_proc) {
    // std::vector<std::string> tokens;
    // std::istringstream ss(args);
    // std::string token;
    // while (ss >> token) {
    //     tokens.push_back(token);
    // }

    std::vector<char*> argv_cstr(argv.size() + 2, nullptr); 
    int i = 0;
    auto program_name = exec_path.filename().string();
    argv_cstr[i++] = program_name.data();

    for (auto& it: argv) {
        argv_cstr[i++] = it.data();
    }

    if (exec_same_proc) {
        // std::cout << "Going to run executable in same proc: " << exec_path.string() << std::endl << std::flush;
        execv(const_cast<char*>(exec_path.c_str()), argv_cstr.data());
        perror("Execv failed");
        exit(-1);
    }

    pid_t pid = fork();
    if (pid == -1) { 
        perror("Fork failed!");
        return;
    }

    // executing in child process
    if (pid == 0) {
        // std::cout << "Going to run executable in new proc: " << exec_path.string() << std::endl << std::flush;
        execv(const_cast<char*>(exec_path.c_str()), argv_cstr.data());
        perror("Execv failed");
        exit(-1);
    }

    waitpid(pid, nullptr, 0);
    return;
}


void cd_cmd(std::string& arg) {
    auto homedir = get_home_directory();

    str_search_replace(arg, "~", homedir.string());
    std::error_code ec;
    std::filesystem::current_path(arg, ec);

    if (ec){
        std::cerr << "cd: " << arg << ": " << ec.message() << std::endl;
    }
}

void exit_cmd() {
    char* histfile = std::getenv("HISTFILE");
    if (histfile == nullptr) exit(0);

    append_history(history_length - hist_num_lines_start, histfile);
    exit(0);
}

void inline print_hist(int i) {
    for (; i <= history_length; i++) {
        HIST_ENTRY* e = history_get(i);
        if (e and e->line)
            std::cout << '\t' <<  i << " " << e->line << std::endl;
    }
}

void history_cmd(std::vector<std::string>& argv) {
    int lastn;
    int i;

    if (argv.size() == 0) print_hist(1);

    else if (argv.size() == 1 and isint(argv.front(), &lastn))
        print_hist(history_length - lastn + 1);

    else {
        if (argv.size() != 2 or argv.front()[0] != '-' or argv.front().size() != 2) {
            std::cerr << "history does not recognize the arguments\n";
            exit(-1);
        }

        switch (argv.front()[1])
        {
        case 'r': {
            if (read_history(argv.back().c_str()) != 0){
                perror("read_history");
                exit(-1);
            }
            break;
        }
        
        case 'w': {
            if (write_history(argv.back().c_str()) != 0){
                perror("write_history");
                exit(-1);
            }
            break;
        }

        case 'a': {
            // append all commands since last command 
            int i ;
            for (i = history_length - 1; i > 0; i--) {
                HIST_ENTRY* e = history_get(i);
                if (!e or !e->line) continue;
                std::string_view sv(e->line);
                if (sv.starts_with("history -a")) break;
            }

            int j = history_length - i;
            if (append_history(j, argv.back().c_str()) != 0){
                perror("append_history");
                exit(-1);
            }
            break;
        }

        default:
            break;
        }
    }
}