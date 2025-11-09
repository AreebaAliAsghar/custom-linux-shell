#include "shell.h"
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>

#define MAX_CMDS 16  // Maximum number of commands in a pipeline

bg_job bg_jobs[MAX_BG];//array storing maximum bg jobs
int bg_count = 0;

// Background Job Management 
void add_bg_job(pid_t pid, const char *cmd) {//adding bg job in array + inc the bg_count
    if (bg_count < MAX_BG) {
        bg_jobs[bg_count].pid = pid;
        strncpy(bg_jobs[bg_count].command, cmd, sizeof(bg_jobs[bg_count].command)-1);
        bg_jobs[bg_count].command[sizeof(bg_jobs[bg_count].command)-1] = '\0';
        bg_count++;
    }
}

void reap_bg_jobs(void) {//Check if any background job has completed and clean it up.
    int status;
    for (int i = 0; i < bg_count; ) {
	//waitpid(pid, &status, WNOHANG): Non-blocking check if a process has finished. Returns >0 if the process ended, 0 if still running.
        pid_t pid = waitpid(bg_jobs[i].pid, &status, WNOHANG);//WNOHANG is particularly useful in scenarios where a parent process needs to perform other tasks while its child processes are running, and it wants to periodically check for child process status without being halted.
        if (pid > 0) {
            printf("[Done] %s (PID %d)\n", bg_jobs[i].command, pid);
            for (int j = i; j < bg_count - 1; j++) bg_jobs[j] = bg_jobs[j+1];
            bg_count--;
        } else i++;
    }
}


static int find_token(char *args[], const char *tok) {
    for (int i = 0; args[i] != NULL; i++)
        if (strcmp(args[i], tok) == 0) return i;
    return -1;
}

static void remove_tokens(char *args[], int start, int end) {
    int i = start, j = end + 1;
    while (args[j] != NULL) args[i++] = args[j++];
    args[i] = NULL;
}

static int extract_redirection(char *args[], char **infile, char **outfile) {
    *infile = NULL;
    *outfile = NULL;

    int pos = find_token(args, "<");
    if (pos >= 0) {
        if (!args[pos + 1]) { fprintf(stderr, "Syntax error after '<'\n"); return -1; }
        *infile = args[pos + 1];
        remove_tokens(args, pos, pos + 1);
    }

    pos = find_token(args, ">");
    if (pos >= 0) {
        if (!args[pos + 1]) { fprintf(stderr, "Syntax error after '>'\n"); return -1; }
        *outfile = args[pos + 1];
        remove_tokens(args, pos, pos + 1);
    }

    return 0;
}

static void run_command_with_redir(char *argv[], const char *infile, const char *outfile) {
    if (infile) {
        int fd = open(infile, O_RDONLY);
        if (fd < 0) { fprintf(stderr, "Cannot open input '%s': %s\n", infile, strerror(errno)); _exit(1); }
        dup2(fd, STDIN_FILENO); close(fd);
    }
    if (outfile) {
        int fd = open(outfile, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd < 0) { fprintf(stderr, "Cannot open output '%s': %s\n", outfile, strerror(errno)); _exit(1); }
        dup2(fd, STDOUT_FILENO); close(fd);
    }
    execvp(argv[0], argv);
    fprintf(stderr, "exec failed for '%s': %s\n", argv[0], strerror(errno));
    _exit(1);
}

int execute(char *arglist[], int background) {
    if (!arglist || !arglist[0]) return 0;

    // Reap finished background jobs before starting new ones
    reap_bg_jobs();

    int pipefds[MAX_CMDS-1][2];
    int cmd_start[MAX_CMDS];  // index of each command start
    int cmd_count = 0;

    // Split commands by '|' in place 
    cmd_start[0] = 0;
    for (int i = 0; arglist[i] != NULL; i++) {
        if (strcmp(arglist[i], "|") == 0) {
            arglist[i] = NULL;           // terminate previous command
            if (++cmd_count >= MAX_CMDS) { fprintf(stderr, "Too many commands\n"); return -1; }
            cmd_start[cmd_count] = i + 1; // start of next command
        }
    }
    cmd_count++; //total commands 

    // Create pipes
    for (int i = 0; i < cmd_count-1; i++)
        if (pipe(pipefds[i]) < 0) { perror("pipe"); return -1; }

    // Fork each command 
    for (int i = 0; i < cmd_count; i++) {
        char *infile = NULL, *outfile = NULL;
        if (extract_redirection(&arglist[cmd_start[i]], &infile, &outfile) < 0) return -1;

        pid_t pid = fork();
        if (pid < 0) { perror("fork"); return -1; }

        if (pid == 0) {
            //Child 

            // stdin from previous pipe 
            if (i > 0) {
                if (dup2(pipefds[i-1][0], STDIN_FILENO) < 0) { perror("dup2 stdin"); _exit(1); }
            }
            // stdout to next pipe 
            if (i < cmd_count-1) {
                if (dup2(pipefds[i][1], STDOUT_FILENO) < 0) { perror("dup2 stdout"); _exit(1); }
            }

            // close all pipe fds 
            for (int j = 0; j < cmd_count-1; j++) { close(pipefds[j][0]); close(pipefds[j][1]); }

            run_command_with_redir(&arglist[cmd_start[i]], infile, outfile);
            // never returns 
        } else {
            // Parent 
            if (!background) {
                int status;
                waitpid(pid, &status, 0);
            } else {
                add_bg_job(pid, arglist[cmd_start[i]]);
                printf("[Background] PID: %d\n", pid);
            }
        }
    }

    // Parent closes all pipe fds 
    for (int i = 0; i < cmd_count-1; i++) { close(pipefds[i][0]); close(pipefds[i][1]); }

    return 0;
}

