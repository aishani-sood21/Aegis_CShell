#include "headers.h"

void setup() {
    hop_set_home();

    char *home_dir = get_project_root();
     if(home_dir){
        //set SHELL_HOME environment variable for prompt display
        if(setenv("SHELL_HOME", home_dir, 1) != 0){
            perror("setenv SHELL_HOME");
        }
        
        // Change to home directory
        if(chdir(home_dir) != 0){
            perror("chdir to home directory");
            exit(1);
        }
    }else{
        // If we can't find project root, use current directory
        char cwd[4096];
        if (getcwd(cwd, sizeof(cwd)) != NULL) {
            setenv("SHELL_HOME", cwd, 1);
        }
    }
}
