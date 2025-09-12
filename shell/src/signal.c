#include "signals.h"
#include "jobs.h"

int ping_command(int argc, char* argv[]){
    if(argc!=3){
        fprintf(stderr, "Usage: ping <pid> <signal_number>\n");
        return 1;
    }
    pid_t pid=atoi(argv[1]);
    int sig=atoi(argv[2]);

    int actual_sig=sig%32;


    if (kill(pid, 0) == -1) {
        if (errno == ESRCH) {
            printf("No such process found\n");
            return 1;
        } else {
            perror("ping");
            return 1;
        }
    }
      if (kill(pid, actual_sig) == -1) {
        perror("ping");
        return 1;
    }

    printf("Sent signal %d to process with pid %d\n",sig, pid);
    return 0;

}


// ----- For E3 (Signal Handling) -----

pid_t fg_pgid=-1;


// SIGINT (Ctrl+C) handler

void handle_sigint(int sig){
    if(fg_pgid>0){
        kill(-fg_pgid, SIGINT); // Send SIGINT to the foreground process group
    }
}

// SIGTSTP (Ctrl+Z) handler
void sigtstp_handler(int sig){
    if(fg_pgid>0){
        kill(-fg_pgid, SIGTSTP); // Send SIGTSTP to the foreground process group

        // char cmd[SHELL_MAX_INPUT];
        // get_job_command(fg_pgid, cmd, sizeof(cmd));
        // int job_num=add_job(fg_pgid, cmd, STOPPED);

        // // printf("\n[%d] Stopped\t%s\n", job_num, cmd);
        // fflush(stdout);
        // fg_pgid=-1; // restoring foregound pgid
    }
}
// Ctrl+D handler

void check_and_handle_eof() {
    // Check if stdin is at EOF
    if (feof(stdin)) {
        printf("logout\n");
        fflush(stdout);

        // Send SIGKILL to all child process groups
        // Iterate backward to avoid issues with array shifting if you remove jobs
        for (int i = job_count - 1; i >= 0; i--) {
            // Use killpg to kill the entire process group
            if (jobs[i].pid > 0) {
                killpg(jobs[i].pid, SIGKILL);
            }
        }
        exit(0);
    }
}
// SIGCHLD handler to reap background processes
// void sigchld_handler(int sig){
//     int status;
//     pid_t pid;

//     //#### LLM Generated Code Begins ######

//     while ((pid = waitpid(-1, &status, WNOHANG | WUNTRACED | WCONTINUED)) > 0) {
//         if (WIFEXITED(status) || WIFSIGNALED(status)) {
//             remove_job(pid); // remove from jobs list
//         } else if (WIFSTOPPED(status)) {
//             update_job_state(pid, STOPPED);
//         } else if (WIFCONTINUED(status)) {
//             update_job_state(pid, RUNNING);
//         }
//     }
//     //#### LLM Generated Code Ends ######
// }

void sigchld_handler(int sig) {
    int status;
    pid_t pid;

    // Reap all children with status changes
    while ((pid = waitpid(-1, &status, WNOHANG | WUNTRACED | WCONTINUED)) > 0) {
        job_t *j = get_job_by_pid(pid);

        if (WIFEXITED(status)) {
            // Clean up finished job
            if (j) {
                printf("[%d]+  Done\t%s\n", j->job_num, j->command);
                fflush(stdout);
                remove_job(pid);
            }
        } else if (WIFSIGNALED(status)) {
            if (j) {
                printf("[%d]+  Terminated by signal\t%s\n", j->job_num, j->command);
                fflush(stdout);
                remove_job(pid);
            }
        } else if (WIFSTOPPED(status)) {
            // Mark job stopped
            if (j) {
                update_job_state(pid, STOPPED);
                printf("\n[%d] Stopped\t%s\n", j->job_num, j->command);
                fflush(stdout);
            } else {
                // If job not previously recorded, add it as stopped
                char tmpcmd[SHELL_MAX_INPUT];
                get_job_command(pid, tmpcmd, sizeof(tmpcmd)); // best-effort
                int jobnum = add_job(pid, tmpcmd, STOPPED);
                if (jobnum > 0) {
                    job_t *newj = get_job_by_pid(pid);
                    if (newj) {
                        printf("\n[%d] Stopped\t%s\n", newj->job_num, newj->command);
                        fflush(stdout);
                    }
                }
            }
        } else if (WIFCONTINUED(status)) {
            if (j) {
                update_job_state(pid, RUNNING);
                printf("[%d] Continued\t%s\n", j->job_num, j->command);
                fflush(stdout);
            }
        }
    }
}

// For Ctrl-D (EOF) handling
void handle_eof() {
    // Send SIGKILL to all child processes
    for (int i = 0; i < job_count; i++) {
        kill(jobs[i].pid, SIGKILL);
    }
    printf("logout\n");
    fflush(stdout);
    exit(0);
}
    

void setup_signal_handlers(){
    struct sigaction sa_int, sa_tstp, sa_chld;

    // Setup SIGINT handler
    sa_int.sa_handler = handle_sigint;
    sigemptyset(&sa_int.sa_mask);
    sa_int.sa_flags = SA_RESTART;
    sigaction(SIGINT, &sa_int, NULL);

    // Setup SIGTSTP handler
    sa_tstp.sa_handler = sigtstp_handler;
    sigemptyset(&sa_tstp.sa_mask);
    sa_tstp.sa_flags = SA_RESTART;
    sigaction(SIGTSTP, &sa_tstp, NULL);

    // Setup SIGCHLD handler
    sa_chld.sa_handler = sigchld_handler;
    sigemptyset(&sa_chld.sa_mask);
    sa_chld.sa_flags = SA_RESTART;
    sigaction(SIGCHLD, &sa_chld, NULL);
}