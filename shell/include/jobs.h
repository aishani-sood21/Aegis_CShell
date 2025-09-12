#ifndef JOBS_H
#define JOBS_H

#include "headers.h"

typedef enum{
    RUNNING,
    STOPPED
} job_state;

// Job structure
typedef struct job {
    pid_t pid;               // Process ID
    char command[SHELL_MAX_INPUT]; // Command line
    int job_num; 
    job_state state;               // Job state
} job_t;

#define MAX_JOBS 100
extern job_t jobs[MAX_JOBS];
extern int job_count;

int execute_bg_jobs(char** args);
void check_background_jobs();
void activites_command();
int add_job(pid_t pid, const char* command, job_state state);
void remove_job(pid_t pid);
void update_job_state(pid_t pid, job_state state);
job_t* get_job_by_pid(pid_t pid);
void get_job_command(pid_t pgid, char *cmd, size_t cmd_size);

#endif // JOBS_H