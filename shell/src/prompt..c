// // #include "headers.h"

// // void prompt() {
// //     struct passwd *pw = getpwuid(getuid());
// //     char *username = pw->pw_name;

// //     char hostN[1024];
// //     gethostname(hostN, sizeof(hostN));

// //     // Buffer for current working directory
// //     char cwd[4096];
// //     if (getcwd(cwd, sizeof(cwd)) == NULL) {
// //         perror("getcwd");
// //         return;   // no return value since this is void
// //     }

// //     // Get project root set by setup.c
// //     char *shell_home = getenv("SHELL_HOME");

// //     if (shell_home && strncmp(cwd, shell_home, strlen(shell_home)) == 0) {
// //         const char *relative = cwd + strlen(shell_home);
// //         if (relative[0] == '\0') relative = "";
// //         printf("<%s@%s:~%s> ", username, hostN, relative);
// //         fflush(stdout);
// //     } else {
// //         printf("<%s@%s:%s> ", username, hostN, cwd);
// //         fflush(stdout);
// //     }

// //     //fflush(stdout);
// // }
// #include "headers.h"
// #include <unistd.h>
// #include <stdio.h>
// #include <string.h>
// #include <pwd.h>

// void prompt() {
//     struct passwd *pw = getpwuid(getuid());
//     char *username = pw->pw_name;

//     char hostN[1024];
//     gethostname(hostN, sizeof(hostN));

//     // Buffer for current working directory
//     char cwd[4096];
//     if (getcwd(cwd, sizeof(cwd)) == NULL) {
//         perror("getcwd");
//         return;
//     }

//     // Get project root set by setup.c
//     char *shell_home = getenv("SHELL_HOME");

//     // Case 1: Current directory is the home directory
//     if (shell_home && strcmp(cwd, shell_home) == 0) {
//         printf("<%s@%s:~> ", username, hostN);
//     }
//     // Case 2: Current directory is a subdirectory of the home directory
//     else if (shell_home && strncmp(cwd, shell_home, strlen(shell_home)) == 0) {
//         const char *relative = cwd + strlen(shell_home);
//         // The path should start with a '/' or be empty if it's the home directory itself
//         if (relative[0] == '/') {
//             printf("<%s@%s:~%s> ", username, hostN, relative);
//         } else {
//             // This case should ideally not happen if paths are well-formed
//             printf("<%s@%s:%s> ", username, hostN, cwd);
//         }
//     }
//     // Case 3: Current directory is not related to the home directory
//     else {
//         printf("<%s@%s:%s> ", username, hostN, cwd);
//     }

//     fflush(stdout);
// }


#include "headers.h"
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <pwd.h>
#include <sys/types.h>

// Global variable to store the shell's home directory
char shell_home[4096];

// Call this function once at the beginning of your main()
void setup_prompt_home() {
    if (getcwd(shell_home, sizeof(shell_home)) == NULL) {
        perror("getcwd");
    }
}

void prompt() {
    // Get username
    struct passwd *pw = getpwuid(getuid());
    char *username = pw->pw_name;

    // Get hostname
    char hostN[1024];
    gethostname(hostN, sizeof(hostN));

    // Get current working directory
    char cwd[4096];
    if (getcwd(cwd, sizeof(cwd)) == NULL) {
        perror("getcwd");
        return;
    }

    // Compare current directory with the shell's home directory
    if (strcmp(cwd, shell_home) == 0) {
        printf("<%s@%s:~> ", username, hostN);
    }
    // Check if current directory is a subdirectory of the shell's home directory
    else if (strncmp(cwd, shell_home, strlen(shell_home)) == 0) {
        // Get the relative path
        const char *relative_path = cwd + strlen(shell_home);
        // Ensure there's a '/' separator if it's not the root of the home dir
        if (relative_path[0] == '/') {
            printf("<%s@%s:~%s> ", username, hostN, relative_path);
        } else {
            // This case should not happen with proper paths, but as a fallback:
            printf("<%s@%s:~/%s> ", username, hostN, relative_path);
        }
    }
    // Current directory is not a subdirectory of the shell's home directory
    else {
        printf("<%s@%s:%s> ", username, hostN, cwd);
    }

    fflush(stdout);
}