#ifndef REDIRECTS_HPP
#define REDIRECTS_HPP

#include <string>
#define REDIRECT_STDOUT 1
#define REDIRECT_STDERR 2
#define NO_REDIRECT 0

typedef struct RedirectInfo {
    int channel; // whether it is stdout or stderr
    int saved_fd; // fd of stdout or stderr
    int open_file_fd; // fd of the file where writing is being redirected to
} RedirectInfo ;


// returns 0 if no redirection, 1 if stdout redirected, 2 if stderr redirected
// if launching external command, child process will inherit redirected fds
// changes args to actual command arguments
// returns the 
RedirectInfo redirect(std::string& args);

// replaces the file to normal stdout/stderr
void undo_redirect(RedirectInfo& arg);


#endif