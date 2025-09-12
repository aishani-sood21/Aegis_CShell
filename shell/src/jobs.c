#include "ShellE.h"
#include "jobs.h"
#include "headers.h"
#include <sys/wait.h>
#include<sys/types.h>
job_t jobs[MAX_JOBS];
int job_count = 0;

//----Helper Functions for Job Control -----

int add_job(pid_t pid, const char* command, job_state state) {
    if (job_count >= MAX_JOBS) {
        printf("Job list full!\n");
        return -1;
    }
    jobs[job_count].pid = pid;
    strncpy(jobs[job_count].command, command, sizeof(jobs[job_count].command) - 1);
    jobs[job_count].job_num = job_count + 1;
    jobs[job_count].state=state;
    job_count++;
    return jobs[job_count - 1].job_num;
}


void remove_job(pid_t pid) {
    for (int i = 0; i < job_count; i++) {
        if (jobs[i].pid == pid) {
            // Shift remaining jobs left
            for (int j = i; j < job_count - 1; j++) {
                jobs[j] = jobs[j + 1];
            }
            job_count--;
            break;
        }
    }
}

void update_job_state(pid_t pid, job_state state) {
    for (int i = 0; i < job_count; i++) {
        if (jobs[i].pid == pid) {
            jobs[i].state = state;
            break;
        }
    }
}

job_t* get_job_by_pid(pid_t pid) {
    for (int i = 0; i < job_count; i++) {
        if (jobs[i].pid == pid) {
            return &jobs[i];
        }
    }
    return NULL;
}



void get_job_command(pid_t pgid, char *cmd, size_t cmd_size) {
    if (!cmd || cmd_size == 0) {
        return;
    }

    // Default to empty string
    cmd[0] = '\0';

    for (int i = 0; i < job_count; i++) {
        if (jobs[i].pid == pgid) {
            // Copy the command string safely
            strncpy(cmd, jobs[i].command, cmd_size - 1);
            cmd[cmd_size - 1] = '\0';  // Ensure null termination
            return;
        }
    }

    // If no job found with this pgid
    snprintf(cmd, cmd_size, "unknown");
}


// Function to execute a command in the background


int execute_bg_jobs(char** args){
    pid_t pid = fork();

    if(pid<0){
        perror("fork");
        return -1;
    }else if(pid==0){
        // Child process
        //### LLM Generated Code Begins ######
         setpgid(0, 0);   // new process group
        fclose(stdin);   // no terminal input
        //### LLM Generated Code Ends ######


        execvp(args[0], args);
        perror("execvp");
        exit(1);
        
        
    }else{
        // Parent process
        jobs[job_count].job_num = job_count + 1;
        jobs[job_count].pid = pid;
        strncpy(jobs[job_count].command, args[0], sizeof(jobs[job_count].command) - 1);
        job_count++;
        printf("[%d] %d\n", job_count, pid);
        fflush(stdout);
        return 0;

    }
}


//### LLM Generated Code Begins ######

void check_background_jobs() {
    int status;
    pid_t pid;

    while ((pid = waitpid(-1, &status, WNOHANG)) > 0) {
        for (int i = 0; i < job_count; i++) {
            if (jobs[i].pid == pid) {
                if (WIFEXITED(status)) {
                    printf("%s with pid %d exited normally\n", jobs[i].command, pid);
                } else {
                    printf("%s with pid %d exited abnormally\n", jobs[i].command, pid);
                }
                fflush(stdout);

                // Remove job from list
                for (int j = i; j < job_count - 1; j++) {
                    jobs[j] = jobs[j + 1];
                }
                job_count--;
                break;
            }
        }
    }
}

//### LLM Generated Code Ends ######

void activites_command() {
    // Clean up any finished background jobs non-blockingly
    check_background_jobs(); // optional, keep to reap finished

    if (job_count == 0) {
        printf("No background jobs\n");
        return;
    }

    // sort by command if desired (your existing code)
    for (int i = 0; i < job_count; i++) {
        for (int j = i + 1; j < job_count; j++) {
            if (strcmp(jobs[i].command, jobs[j].command) > 0) {
                job_t tmp = jobs[i];
                jobs[i] = jobs[j];
                jobs[j] = tmp;
            }
        }
    }

    for (int i = 0; i < job_count; i++) {
        const char *state_str = (jobs[i].state == RUNNING) ? "Running" : "Stopped";
        printf("[%d] : %s - %s\n", jobs[i].pid, jobs[i].command, state_str);
    }
}
