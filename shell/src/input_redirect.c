#include "ShellE.h"




// Function to parse redirection operators
void parse_redirections(char **args, int *argc, redirection_t *redir) {
    redir->input_file = NULL;
    redir->output_file = NULL;
    redir->append_mode = 0;
    
    int new_argc = 0;
    
    for(int i=0;i<*argc;i++){
        if(strcmp(args[i],"<")==0){
            // Input redirection
            if(i + 1 < *argc){
                redir->input_file=args[i + 1]; // Last one takes effect
                i++; // Skip the filename
            }
        }else if(strcmp(args[i],">")==0){
            // Output redirection (overwrite)
            if(i+1<*argc){
                redir->output_file=args[i + 1]; // Last one takes effect
                redir->append_mode=0;
                i++; // Skip the filename
            }
        }else if(strcmp(args[i], ">>")==0){
            // Output redirection (append)
            if(i+1<*argc){
                redir->output_file=args[i+1]; // Last one takes effect
                redir->append_mode=1;
                i++; // Skip the filename
            }
        }else{
            // Regular argument
            args[new_argc++]=args[i];
        }
    }
    
    args[new_argc]=NULL;
    *argc=new_argc;
}

// Function to setup redirections
int setup_redirections(redirection_t *redir){
    // Handle input redirection
    if (redir->input_file){
        int input_fd=open(redir->input_file, O_RDONLY);
        if (input_fd == -1) {
            printf("No such file or directory\n");
            return -1;
        }
        dup2(input_fd, STDIN_FILENO);
        close(input_fd);
    }
    
    // Handle output redirection
    if (redir->output_file){
        int output_fd;
        if (redir->append_mode){
            // Append mode
            output_fd=open(redir->output_file, O_WRONLY | O_CREAT | O_APPEND, 0644);
        } else {
            // Overwrite mode
            output_fd=open(redir->output_file, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        }
        
        if(output_fd==-1){
            perror("open");
            return -1;
        }
        
        dup2(output_fd, STDOUT_FILENO);
        close(output_fd);
    }
    
    return 0;
}