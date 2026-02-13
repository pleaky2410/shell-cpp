#include "redirects.hpp"
#include "helpers.hpp"
#include <unistd.h>
#include <fcntl.h>
#include <filesystem>


#define SYM_REDIRECT_STDOUT "1>"
#define SYM_REDIRECT_DEFAULT ">" // redirects stdout as well
#define SYM_REDIRECT_STDERR "2>"

#define SYM_REDIRECT_STDOUT_APPEND "1>>"
#define SYM_REDIRECT_DEFAULT_APPEND ">>" // redirects stdout as well
#define SYM_REDIRECT_STDERR_APPEND "2>>"


// function that acutally performs the redirection
// chanel is either stdout or stderr
// adds fds to struct
void redirect_to_file(RedirectInfo& rinfo) {
    // check if file exists
    auto flags =  O_CREAT  | O_WRONLY;
    if (rinfo.append) flags = flags | O_APPEND;

    int file_fd = open(rinfo.fn.c_str(), flags, S_IRUSR | S_IWUSR);
    if (file_fd == -1) {
        perror("open");
        exit(-1);
    }

    int bookmark_exist_stream;
    if (rinfo.channel == REDIRECT_STDOUT) {
        bookmark_exist_stream = dup(STDOUT_FILENO);
        dup2(file_fd, STDOUT_FILENO);
    }
    else {
        bookmark_exist_stream = dup(STDERR_FILENO);
        dup2(file_fd, STDERR_FILENO);
    }

    rinfo.saved_fd = bookmark_exist_stream;
    rinfo.open_file_fd = file_fd;
}

RedirectInfo redirect(std::vector<std::string>& argv) {
    if (argv.size() < 2) {
        return {NO_REDIRECT, -1, -1};
    }

    // redirect stdout
    size_t start;
    int res;
    bool append = false;
    std::string file_path;
    std::vector<std:: string>::iterator it;



    if (((it = std::find(argv.begin(), argv.end(), SYM_REDIRECT_STDOUT_APPEND)) != argv.end()) or ((it = std::find(argv.begin(), argv.end(), SYM_REDIRECT_DEFAULT_APPEND)) != argv.end())) {
        file_path = *std::next(it);
        res = REDIRECT_STDOUT;
        append = true;
    }

    else if ((it = std::find(argv.begin(), argv.end(), SYM_REDIRECT_STDERR_APPEND)) != argv.end()) {
        file_path = *std::next(it);
        res = REDIRECT_STDERR;
        append = true;
    }

    else if (((it = std::find(argv.begin(), argv.end(), SYM_REDIRECT_STDOUT)) != argv.end()) or ((it = std::find(argv.begin(), argv.end(), SYM_REDIRECT_DEFAULT)) != argv.end())) {
        file_path = *std::next(it);
        res = REDIRECT_STDOUT;
    }

    else if ((it = std::find(argv.begin(), argv.end(), SYM_REDIRECT_STDERR)) != argv.end()) {
        file_path = *std::next(it);
        res = REDIRECT_STDERR;
    }
    // // redirect stdout with append
    // if ((start = args.find(SYM_REDIRECT_STDOUT_APPEND)) != std::string::npos) {
    //     file_path = args.substr(start + 3);
    //     res =  REDIRECT_STDOUT;
    //     append = true;
    // }

    // // redirect stderr with append
    // else if ((start = args.find(SYM_REDIRECT_STDERR_APPEND)) != std::string::npos) {
    //     file_path = args.substr(start + 3);
    //     res = REDIRECT_STDERR;
    //     append = true;
    // }

    // // redirect stdout with append (default)
    // else if ((start = args.find(SYM_REDIRECT_DEFAULT_APPEND)) != std::string::npos) {
    //     file_path = args.substr(start + 2);
    //     res =  REDIRECT_STDOUT;
    //     append = true;
    // }

    // // redirect stdout
    // else if ((start = args.find(SYM_REDIRECT_STDOUT)) != std::string::npos) {
    //     file_path = args.substr(start + 2);
    //     res = REDIRECT_STDOUT;
    // } 
    
    // // redirect stderr 
    // else if ((start = args.find(SYM_REDIRECT_STDERR)) != std::string::npos) {
    //     file_path = args.substr(start + 2);
    //     res =  REDIRECT_STDERR;
    // }

    // // redirect stdout (default symbol); needs to be the last to be checked otherwise overwrites the others
    // else if ((start = args.find(SYM_REDIRECT_DEFAULT)) != std::string::npos) {
    //     file_path = args.substr(start + 1);
    //     res =  REDIRECT_STDOUT;
    // }

    else
        return {NO_REDIRECT, -1, -1};

    argv.erase(it, argv.end());
    // args = args.substr(0, start);
    trim(file_path);
    // trim(args);

   // if (file_path.find(' ') != std::string::npos) {
    //     std::cerr << "Not a valid file path for redirection\n";
    //     exit(127);
    // }

    auto fp = std::filesystem::path(file_path);
    return {res, -1, -1, fp, append};
}

void undo_redirect(RedirectInfo& arg) {
    if (arg.channel == REDIRECT_STDOUT) 
        dup2(arg.saved_fd, STDOUT_FILENO);
    else 
        dup2(arg.saved_fd, STDERR_FILENO);

    close(arg.open_file_fd);
    close(arg.saved_fd);
}