#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <limits.h>
#include"hop.h"


static char prevDir[4096]="";
static char shell_home[4096] = "";

// Helper to find the mini-project1 root directory
char* get_project_root() {
    static char project_root[4096] = "";
    if (project_root[0] != '\0') return project_root;
    char cwd[4096];
    if (getcwd(cwd, sizeof(cwd)) == NULL) return NULL;
    char temp[4096];
    strncpy(temp, cwd, sizeof(temp));
    while (1) {
        char *base = strrchr(temp, '/');
        if (base == NULL) break;
        if (strcmp(base + 1, "shell") == 0) {
            strncpy(project_root, temp, sizeof(project_root));
            break;
        }
        *base = '\0';
    }
    return project_root;
}
void hop_set_home() {
    if (getcwd(shell_home, sizeof(shell_home)) == NULL) {
        perror("getcwd");
    }
}

void hopComm(int argc, char* argv[]){
    char cwd[4096];
    getcwd(cwd, sizeof(cwd));
    for (int i = 1; i < argc || (argc == 1 && i == 1); i++) {
        const char* arg;
        if (argc == 1) {
            arg = "~";
        } else {
            arg = argv[i];
        }
        if (strcmp(arg, "~") == 0) {
            if (shell_home[0] != '\0' && chdir(shell_home) == 0) {
                strcpy(prevDir, cwd);
                getcwd(cwd, sizeof(cwd));
            }
        } else if (strcmp(arg, ".") == 0) {
            continue;
        } else if (strcmp(arg, "..") == 0) {
            if (chdir("..") == 0) {
                strcpy(prevDir, cwd);
                getcwd(cwd, sizeof(cwd));
            }
        } else if (strcmp(arg, "-") == 0) {
            if (strlen(prevDir) > 0) {
                char temp[4096];
                strcpy(temp, cwd);
                if (chdir(prevDir) == 0) {
                    strcpy(prevDir, temp);
                    getcwd(cwd, sizeof(cwd));
                }
            }
        } else {
            // Expand ~ at the start of the path
            //##### LLM Generated Code Begins ######
            char expanded[4096];
            if (arg[0] == '~') {
                snprintf(expanded, sizeof(expanded), "%s%s", shell_home, arg + 1);
                arg = expanded;
            }
            if (chdir(arg) == 0) {
                strcpy(prevDir, cwd);
                getcwd(cwd, sizeof(cwd));
            }
            //##### LLM Generated Code Ends ######
        }
    }
}