#include "redirects.hpp"
#include "helpers.hpp"
#include <unistd.h>
#include <fcntl.h>


#define SYM_REDIRECT_STDOUT "1>"
#define SYM_REDIRECT_DEFAULT '>' // redirects stdout as well
#define SYM_REDIRECT_STDERR "2>"

#define SYM_REDIRECT_STDOUT_APPEND "1>>"
#define SYM_REDIRECT_DEFAULT_APPEND ">>" // redirects stdout as well
#define SYM_REDIRECT_STDERR_APPEND "2>>"


// function that acutally performs the redirection
// chanel is either stdout or stderr
// returns the saved fd of stdout or stderr
inline RedirectInfo redirect_to_file(std::filesystem::path& file, int channel, bool append=false) {
    // check if file exists
    auto flags =  O_CREAT  | O_WRONLY;
    if (append) flags = flags | O_APPEND;

    int file_fd = open(file.c_str(), flags, S_IRUSR | S_IWUSR);
    if (file_fd == -1) {
        std::cerr << "Could not open file " << file.c_str() << std::endl;
        exit(127);
    }

    int bookmark_exist_stream;
    if (channel == REDIRECT_STDOUT) {
        bookmark_exist_stream = dup(STDOUT_FILENO);
        dup2(file_fd, STDOUT_FILENO);
    }
    else {
        bookmark_exist_stream = dup(STDERR_FILENO);
        dup2(file_fd, STDERR_FILENO);
    }

    return {channel, bookmark_exist_stream, file_fd};
}

RedirectInfo redirect(std::string& args) {

    // redirect stdout
    size_t start;
    int res;
    bool append = false;
    std::string file_path;

    // redirect stdout with append
    if ((start = args.find(SYM_REDIRECT_STDOUT_APPEND)) != std::string::npos) {
        file_path = args.substr(start + 3);
        res =  REDIRECT_STDOUT;
        append = true;
    }

    // redirect stderr with append
    else if ((start = args.find(SYM_REDIRECT_STDERR_APPEND)) != std::string::npos) {
        file_path = args.substr(start + 3);
        res = REDIRECT_STDERR;
        append = true;
    }

    // redirect stdout with append (default)
    else if ((start = args.find(SYM_REDIRECT_DEFAULT_APPEND)) != std::string::npos) {
        file_path = args.substr(start + 2);
        res =  REDIRECT_STDOUT;
        append = true;
    }

    // redirect stdout
    else if ((start = args.find(SYM_REDIRECT_STDOUT)) != std::string::npos) {
        file_path = args.substr(start + 2);
        res = REDIRECT_STDOUT;
    } 
    
    // redirect stderr 
    else if ((start = args.find(SYM_REDIRECT_STDERR)) != std::string::npos) {
        file_path = args.substr(start + 2);
        res =  REDIRECT_STDERR;
    }

    // redirect stdout (default symbol); needs to be the last to be checked otherwise overwrites the others
    else if ((start = args.find(SYM_REDIRECT_DEFAULT)) != std::string::npos) {
        file_path = args.substr(start + 1);
        res =  REDIRECT_STDOUT;
    }

    else
        return {NO_REDIRECT, -1, -1};

    args = args.substr(0, start);
    trim(file_path);
    trim(args);

    if (file_path.find(' ') != std::string::npos) {
        std::cerr << "Not a valid file path for redirection\n";
        exit(127);
    }

    auto fp = std::filesystem::path(file_path);
    return redirect_to_file(fp, res, append);
}

void undo_redirect(RedirectInfo& arg) {
    if (arg.channel == REDIRECT_STDOUT) 
        dup2(arg.saved_fd, STDOUT_FILENO);
    else 
        dup2(arg.saved_fd, STDERR_FILENO);

    close(arg.open_file_fd);
    close(arg.saved_fd);
}