#include "launcher.hpp"
#include "cmds.hpp"
#include "parser.hpp"
#include <vector>
#include <array>
#include <set>
#include <unistd.h>
#include <poll.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <unordered_map>
#include <ranges>


#define MAX_READ_SIZE 4096

using Pipe = std::array<int, 2>;
using PipeIndex = int;

inline std::pair<PipeIndex, const RedirectInfo*> get_write_match(int r_fd_idx, const std::vector<std::pair<PipeIndex,std::pair<PipeIndex,const RedirectInfo*>>>&tee_proc_pipes){
    for (const auto& s: tee_proc_pipes)
        if (s.first == r_fd_idx)  return s.second;
    std::cerr << "Could not find fd (index " << r_fd_idx << ") in all polled fds\n";
    exit(-1);
}


inline void write_to_fd(int w_fd, char* buffer, int b_write) {
    int n, acc = 0;
    while (acc != b_write) {
        n = write(w_fd, buffer + acc, b_write - acc);
        if (n == -1) {
            close(w_fd);
            std::cerr << "Error while writing to pipe. Exiting\n";
            exit(-1);
        }
        acc += n;
    }
}

inline int read_n_write(char* read_buffer, int r_fd, int w_fd, int file_fd) { // returns 0 if EOF, 1 otherwise
    memset(read_buffer, 0, MAX_READ_SIZE);
    int b_read = read(r_fd, read_buffer, MAX_READ_SIZE);

    if (b_read == -1) {
        close(r_fd);
        std::cerr << "Error while reading from pipe. Exiting\n";
        exit(-1);
    }

    if (b_read == 0) return 0; // EOF
    write_to_fd(w_fd, read_buffer, b_read);
    write_to_fd(file_fd, read_buffer, b_read);
    return 1;
}


inline void tee_proc(const std::vector<Pipe>&pipes, const std::vector<std::pair<PipeIndex,std::pair<PipeIndex,const RedirectInfo*>>>&tee_proc_pipes) {
    // close the read end from write pipes and write end from read pipes
    std::vector<struct pollfd> pollfds;
    pollfds.reserve(tee_proc_pipes.size());
    for (const auto& rwpipe: tee_proc_pipes) {
        close(pipes.at(rwpipe.first)[1]);
        close(pipes.at(rwpipe.second.first)[0]);

        struct pollfd newfd;
        newfd.fd = pipes.at(rwpipe.first)[0];
        newfd.events = POLL_IN;
        pollfds.push_back(std::move(newfd));
    }

    std::unordered_map<PipeIndex, int> output_fds; // maps input pipe index to output file fd
    int num_open_fds = pollfds.size();

    char read_buffer[MAX_READ_SIZE];

    // do stuff
    while (num_open_fds) {
        // ret represents how many fds have smth pending 
        int ret = poll(pollfds.data(), (nfds_t) pollfds.size(), -1);
        if (-1 == ret) {
            perror("poll");
            exit(-1);
        }
        if (0 == ret) { 
            std::cerr << "Poll exited with timeout but timeout was not set\n";
            exit(-1);
        }

        int num_matches = 0;
        for (int i = 0; i < pollfds.size(); i++) {
            auto& pollinfo = pollfds[i];
            if (pollinfo.fd == -1) continue;
            bool eof = false;

            if (pollinfo.revents & (POLLIN | POLLHUP)) {
                const auto& writeinfo = get_write_match(i, tee_proc_pipes);
                int file_fd; 
                auto it = output_fds.find(i);
                if (it == output_fds.end()) {
                    auto flags =  O_CREAT  | O_WRONLY;
                    if (writeinfo.second->append) flags = flags | O_APPEND;
                    file_fd = open(writeinfo.second->fn.c_str(), flags, S_IRUSR | S_IWUSR);
                    if (-1 == file_fd) {
                        perror("open");
                        exit(-1);
                    }
                    output_fds.emplace(i, file_fd);
                } else {
                    file_fd = it->second;
                }

                eof = !read_n_write(read_buffer, pollinfo.fd, pipes[writeinfo.first][1], file_fd);
                num_matches++;
            }

            if ((pollinfo.revents & POLLHUP) || eof) {
                pollinfo.fd = -1;
                num_open_fds--;
            }

            if (pollinfo.revents & POLLERR) {
                std::cerr << "Some errror happened during poll. Exiting";
                exit(-1);
            }
        }

        if (num_matches != ret) {
            std::cerr << "Number of actual file descriptors with smth to read (" << num_matches << ") different from return of poll (" << ret << ").Exiting\n";
            exit(-1);
        }
    }

    // close remaining fds
    for (const auto& rwpipe: tee_proc_pipes) {
        close(pipes.at(rwpipe.first)[0]);
        close(pipes.at(rwpipe.second.first)[1]);
    }

    // close open files 
    for (auto& s: output_fds) {
        close(s.second);
    }
}


struct ProcessLaunchInfo {
    PipeIndex rpipe_idx;
    PipeIndex wpipe_idx;
    bool redirect;
};


void launch_commands(std::vector<Command>& commands, const EnvPath& path_env) {
    std::vector<int> pids(commands.size());
    std::vector<Pipe> pipes; // all pipes
    std::vector<ProcessLaunchInfo> proc_launch_info(commands.size(), {-1, -1, false}); // index for read pipe/write pipe, -1 for no pipe
    std::vector<std::pair<PipeIndex,std::pair<PipeIndex, const RedirectInfo*>>> tee_process_pipes; // index for {read, {write, filename}} pipes for tee process;
    std::set<PipeIndex> close_all_pipes_ends_parent;

    if (commands.size() < 2) {
        std::cerr << "launch_commands called with less than 2 commands, use parse_command instead\n";
        exit(-1);
    }

    for (int i = 0; i < commands.size() - 1; i++) {

        if (commands[i].redirect.channel == REDIRECT_STDOUT and !IS_CMD_BUILTIN(commands[i + 1])) { // in this case, we need a tee process
            Pipe read_pipe; // relative to tee process, it is write process for some other process
            Pipe write_pipe; // relative to tee process, it is read process for some other process

            if (pipe2(read_pipe.data(), O_CLOEXEC) != 0) {
                perror("pipe2");
                exit(-1);
            }

            if (pipe2(write_pipe.data(), O_CLOEXEC) != 0) {
                perror("pipe2");
                exit(-1);
            }

            std::pair<PipeIndex,std::pair<PipeIndex, const RedirectInfo*>> tee_prc;
            proc_launch_info[i].wpipe_idx = pipes.size();
            tee_prc.first = pipes.size();
            pipes.push_back(std::move(read_pipe));

            proc_launch_info[i + 1].rpipe_idx = pipes.size(); // read pipe for this process
            tee_prc.second.first = pipes.size();
            tee_prc.second.second = &(commands[i].redirect);
            pipes.push_back(std::move(write_pipe));

            tee_process_pipes.push_back(std::move(tee_prc));
        } 

        // builtin commands to not receive any input over stdin, so perform redirection immediately instead of tee proc
        else if ((commands[i].redirect.channel == REDIRECT_STDOUT and IS_CMD_BUILTIN(commands[i + 1])) or commands[i].redirect.channel == REDIRECT_STDERR) {
            proc_launch_info[i].redirect = true;
        }

        // in this case, we do not need a pipe bc builtin cmd is not going to need it, just route stdout to /dev/null
        else if (commands[i].redirect.channel == NO_REDIRECT and IS_CMD_BUILTIN(commands[i + 1])) {
            commands[i].redirect.append = false;
            commands[i].redirect.fn = std::filesystem::path("/dev/null");
            commands[i].redirect.channel = REDIRECT_STDOUT;
            proc_launch_info[i].redirect = true;
        }

        
        else {
            Pipe p; // pipe between this process and the next;

            if (pipe2(p.data(), O_CLOEXEC) != 0) {
                perror("pipe2");
                exit(-1);
            }

            proc_launch_info[i].wpipe_idx = pipes.size();
            close_all_pipes_ends_parent.insert(pipes.size());
            proc_launch_info[i + 1].rpipe_idx = pipes.size();


            pipes.push_back(std::move(p));
        }
    }


    for (int i = 0; i < commands.size(); i++) {
        int pid;
        if ((pid = fork()) == -1) {
            perror("fork");
            exit(-1);
        }

        // child process
        if (pid == 0) {
            int index = i;
            ProcessLaunchInfo& proc_linfo = proc_launch_info[index];

            // close all other pipes
            for (int j = 0; j < pipes.size(); j++) {
                if (j != proc_linfo.rpipe_idx and j != proc_linfo.wpipe_idx) {
                    close(pipes[j][0]);
                    close(pipes[j][1]);
                }
            }

            if (proc_linfo.rpipe_idx != -1) {
                const auto& rpipe =  pipes.at(proc_linfo.rpipe_idx);
                dup2(rpipe[0], STDIN_FILENO);
                close(rpipe[1]); // close write end
                close(rpipe[0]); // close read end, as it is now duplicated (STDIN_FILENO already points there)
            }

            if (proc_linfo.wpipe_idx != -1) {
                const auto& wpipe =  pipes.at(proc_linfo.wpipe_idx);
                dup2(wpipe[1], STDOUT_FILENO);
                close(wpipe[0]); // close read end
                close(wpipe[1]); // close write end, as it is now duplicated (STDOUT_FILENO already points there)
            }

            parse_command(commands.at(index), path_env, true, proc_linfo.redirect);
            exit(0);
        }

        else {
            pids[i] = pid;
        }
    }

    // close all ends in parent process where it is a pipe between 2 children
    for (PipeIndex i: close_all_pipes_ends_parent) {
        close(pipes[i][0]);
        close(pipes[i][1]);
    }

    // in this case, stdout from at least one process needs to be duplicated; use current process as tee
    if (tee_process_pipes.size()) 
        tee_proc(pipes, tee_process_pipes);
    else if (close_all_pipes_ends_parent.size() != pipes.size()) {
        std::cerr << "If no tee process, parent needs to close all pipes (" << close_all_pipes_ends_parent.size() << " vs " << pipes.size() << ")\n";
        exit(-1);
    }

    for (auto pid: pids) {
        waitpid(pid, nullptr, 0);
    }
}



void parse_command(Command& command, const EnvPath& path_env, bool extern_exec_same_proc, bool redirect) { 
    if (command.cmd_type == CommandType::EXIT)
        exit_cmd();

    // change stdout and stderr
    if (redirect and command.redirect.channel != NO_REDIRECT) {
        redirect_to_file(command.redirect);
    }

    switch (command.cmd_type)
    {
    case CommandType::ECHO:

        for (int i = 0; i < command.argv.size(); i++) {
            if (i) std::cout << ' ';
            std::cout << command.argv[i];
        }
        std::cout << std::endl;
        break;
    
    case CommandType::PWD:
        std::cout << std::filesystem::current_path().string() << std::endl;
        break;
    
    case CommandType::CD:
        if (command.argv.size() != 1) {
            std::cerr << "type received more than 1 input. Exiting\n";
            exit(-1);
        }
        cd_cmd(command.argv[0]);
        break;

    case CommandType::HISTORY:
        history_cmd(command.argv);
        break;
    
    case CommandType::TYPE:
        if (command.argv.size() != 1) {
            std::cerr << "type received more than 1 input. Exiting\n";
            exit(-1);
        }
        type_cmd(command.argv[0], path_env);
        std::cout << std::endl;
        break;
    
    case CommandType::UNKNOWN: {
        auto isexec = get_executable_path(command.command, path_env);

        // this is an executable program in our PATH, let's run it
        if (isexec.first)  { 
            run_external_executable(std::filesystem::path(isexec.second), command.argv, extern_exec_same_proc);
            break;
        }

        std::cout << command.command << ": command not found\n";
        break;
    }

    default:
        break;
    }
  
    // if executable runs in the same process, this will never run, bu thats okay because it means this was just a child process
    if (redirect and command.redirect.channel != NO_REDIRECT) undo_redirect(command.redirect);
    return;
}

