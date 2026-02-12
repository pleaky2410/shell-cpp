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



void launch_commands(std::vector<Command>& commands, const EnvPath& path_env) {
    std::vector<int> pids(commands.size());
    std::vector<Pipe> pipes; // all pipes
    std::vector<std::pair<PipeIndex,PipeIndex>> pipes_per_process(commands.size(), {-1, -1}); // index for read pipe/write pipe, -1 for no pipe
    std::vector<std::pair<PipeIndex,std::pair<PipeIndex, const RedirectInfo*>>> tee_process_pipes; // index for {read, {write, filename}} pipes for tee process;
    std::set<PipeIndex> close_all_pipes_ends_parent;

    if (commands.size() < 2) {
        std::cerr << "launch_commands called with less than 2 commands, use parse_command instead\n";
        exit(-1);
    }

    for (int i = 0; i < commands.size() - 1; i++) {
        if (commands[i].redirect.channel == REDIRECT_STDOUT) { // in this case, we need a tee process
            std::cerr << "None fall here!\n";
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
            pipes_per_process[i].second = pipes.size(); // write pipe for this process
            tee_prc.first = pipes.size();
            pipes.push_back(std::move(read_pipe));

            pipes_per_process[i + 1].first = pipes.size(); // read pipe for this process
            tee_prc.second.first = pipes.size();
            tee_prc.second.second = &(commands[i].redirect);
            pipes.push_back(std::move(write_pipe));

            tee_process_pipes.push_back(std::move(tee_prc));
        } 
        
        else {
            Pipe p; // pipe between this process and the next;

            if (pipe2(p.data(), O_CLOEXEC) != 0) {
                perror("pipe2");
                exit(-1);
            }

            pipes_per_process[i].second = pipes.size();
            close_all_pipes_ends_parent.insert(pipes.size());
            pipes_per_process[i + 1].first = pipes.size();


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
            std::pair<PipeIndex,PipeIndex>& rw_pipes = pipes_per_process[index];

            // close all other pipes
            for (int j = 0; j < pipes.size(); j++) {
                if (j != rw_pipes.first and j != rw_pipes.second) {
                    close(pipes[j][0]);
                    close(pipes[j][1]);
                }
            }

            if (rw_pipes.first != -1) {
                const auto& rpipe =  pipes.at(rw_pipes.first);
                dup2(rpipe[0], STDIN_FILENO);
                close(rpipe[1]); // close write end
                close(rpipe[0]); // close read end, as it is now duplicated (STDIN_FILENO already points there)
            }

            if (rw_pipes.second != -1) {
                const auto& wpipe =  pipes.at(rw_pipes.second);
                dup2(wpipe[1], STDOUT_FILENO);
                close(wpipe[0]); // close read end
                close(wpipe[1]); // close write end, as it is now duplicated (STDOUT_FILENO already points there)
            }


            bool needs_space = parse_command(commands.at(index), path_env, true, false);
            if (needs_space) std::cout << std::endl;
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



bool parse_command(Command& command, const EnvPath& path_env, bool extern_exec_same_proc, bool redirect) { 
    if (command.cmd_type == CommandType::EXIT) {
      exit(0);
    }

    // change stdout and stderr
    if (redirect and command.redirect.channel != NO_REDIRECT) {
        redirect_to_file(command.redirect);
    }

    bool space = true;
    switch (command.cmd_type)
    {
    case CommandType::ECHO:
      std::cout << command.args;
      break;
    
    case CommandType::PWD:
      std::cout << std::filesystem::current_path().string();
      break;
    
    case CommandType::CD:
      cd_cmd(command.args);
      space = false;
      break;
    
    case CommandType::TYPE:
      type_cmd(command.args, path_env);
      break;
    
    case CommandType::UNKNOWN: {
      auto isexec = get_executable_path(command.command, path_env);

      // this is an executable program in our PATH, let's run it
      if (isexec.first)  { 
        run_external_executable(std::filesystem::path(isexec.second), command.args, extern_exec_same_proc);
        space = false;
        break;
      }

      std::cout << command.command << ": command not found";
      break;
    }

    default:
      break;
    }
  
    // if executable runs in the same process, this will never run, bu thats okay because it means this was just a child process
    if (redirect and command.redirect.channel != NO_REDIRECT) undo_redirect(command.redirect);
    return space;
}

