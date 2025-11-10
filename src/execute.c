// src/execute.c
// Multiple-pipe + per-command < and > support.
// Foreground execution returns the exit code of the last command in the pipeline.
// Background execution registers the pipeline as a background job and returns 0.

#include "shell.h"
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>

#define MAX_CMDS 16  // Maximum pipeline stages

/* Background job storage (implemented in this file) */
bg_job bg_jobs[MAX_BG];
int bg_count = 0;

void add_bg_job(pid_t pid, const char *cmd) {
    if (bg_count < MAX_BG) {
        bg_jobs[bg_count].pid = pid;
        strncpy(bg_jobs[bg_count].command, cmd, sizeof(bg_jobs[bg_count].command)-1);
        bg_jobs[bg_count].command[sizeof(bg_jobs[bg_count].command)-1] = '\0';
        bg_count++;
    }
}

void reap_bg_jobs(void) {
    int status;
    for (int i = 0; i < bg_count; ) {
        pid_t p = waitpid(bg_jobs[i].pid, &status, WNOHANG);
        if (p > 0) {
            printf("[Done] %s (PID %d)\n", bg_jobs[i].command, p);
            for (int j = i; j < bg_count - 1; j++) bg_jobs[j] = bg_jobs[j + 1];
            bg_count--;
        } else {
            i++;
        }
    }
}

/* Helpers for parsing redirection tokens in a sub-argv array */
static int find_token(char *args[], const char *tok) {
    for (int i = 0; args[i] != NULL; ++i) {
        if (strcmp(args[i], tok) == 0) return i;
    }
    return -1;
}

/* remove tokens in args[] from start..end inclusive (indices relative to args[]) */
static void remove_tokens(char *args[], int start, int end) {
    int i = start, j = end + 1;
    while (args[j] != NULL) {
        args[i++] = args[j++];
    }
    args[i] = NULL;
}

/* Extract infile/outfile from a command's argv (args points to beginning of that command)
   On success returns 0 and sets *infile and *outfile to filenames (or NULL).
   On syntax error returns -1.
*/
static int extract_redirection(char *args[], char **infile, char **outfile) {
    *infile = NULL;
    *outfile = NULL;

    int pos = find_token(args, "<");
    if (pos >= 0) {
        if (!args[pos + 1]) { fprintf(stderr, "Syntax error: expected filename after '<'\n"); return -1; }
        *infile = args[pos + 1];
        remove_tokens(args, pos, pos + 1);
    }

    pos = find_token(args, ">");
    if (pos >= 0) {
        if (!args[pos + 1]) { fprintf(stderr, "Syntax error: expected filename after '>'\n"); return -1; }
        *outfile = args[pos + 1];
        remove_tokens(args, pos, pos + 1);
    }

    return 0;
}

/* The execute function:
   - arglist: token array (NULL terminated)
   - background: 0 => foreground (wait and return exit code of last command)
                 1 => background (do not wait; register job; return 0)
   Returns:
     >= 0 : exit code of the last command (foreground), or 0 for background
     -1   : error occurred in parsing or during setup
*/
int execute(char *arglist[], int background) {
    if (!arglist || !arglist[0]) return 0;

    /* tidy finished BG jobs first */
    reap_bg_jobs();

    int cmd_start[MAX_CMDS];  // indices in arglist where each command starts
    int cmd_count = 0;

    /* build cmd_start[] by splitting on '|' */
    cmd_start[0] = 0;
    for (int i = 0; arglist[i] != NULL; ++i) {
        if (strcmp(arglist[i], "|") == 0) {
            arglist[i] = NULL; // terminate previous command argv
            cmd_count++;
            if (cmd_count >= MAX_CMDS) { fprintf(stderr, "Too many pipeline stages (max %d)\n", MAX_CMDS); return -1; }
            cmd_start[cmd_count] = i + 1;
        }
    }
    cmd_count++; // total commands

    /* create pipes */
    int pipes[MAX_CMDS - 1][2];
    for (int i = 0; i < cmd_count - 1; ++i) {
        if (pipe(pipes[i]) < 0) {
            perror("pipe");
            for (int j = 0; j < i; ++j) { close(pipes[j][0]); close(pipes[j][1]); }
            return -1;
        }
    }

    pid_t pids[MAX_CMDS];

    for (int i = 0; i < cmd_count; ++i) {
        char *infile = NULL, *outfile = NULL;
        if (extract_redirection(&arglist[cmd_start[i]], &infile, &outfile) < 0) {
            /* cleanup pipes we created */
            for (int j = 0; j < cmd_count - 1; ++j) { close(pipes[j][0]); close(pipes[j][1]); }
            return -1;
        }

        pid_t pid = fork();
        if (pid < 0) {
            perror("fork");
            for (int j = 0; j < cmd_count - 1; ++j) { close(pipes[j][0]); close(pipes[j][1]); }
            return -1;
        }

        if (pid == 0) {
            /* CHILD PROCESS */

            /* make stdout line-buffered in children (helps interactive output) */
            setvbuf(stdout, NULL, _IOLBF, 0);

            /* if not first command, read from previous pipe */
            if (i > 0) {
                if (dup2(pipes[i - 1][0], STDIN_FILENO) < 0) { perror("dup2 stdin"); _exit(1); }
            }

            /* if not last command, write to this pipe */
            if (i < cmd_count - 1) {
                if (dup2(pipes[i][1], STDOUT_FILENO) < 0) { perror("dup2 stdout"); _exit(1); }
            }

            /* apply infile redirection (overrides any pipe if both set) */
            if (infile) {
                int fd = open(infile, O_RDONLY);
                if (fd < 0) { fprintf(stderr, "Unable to open input '%s': %s\n", infile, strerror(errno)); _exit(1); }
                if (dup2(fd, STDIN_FILENO) < 0) { perror("dup2 infile"); close(fd); _exit(1); }
                close(fd);
            }

            /* apply outfile redirection (overrides pipe output if last stage) */
            if (outfile) {
                int fd = open(outfile, O_WRONLY | O_CREAT | O_TRUNC, 0644);
                if (fd < 0) { fprintf(stderr, "Unable to open output '%s': %s\n", outfile, strerror(errno)); _exit(1); }
                if (dup2(fd, STDOUT_FILENO) < 0) { perror("dup2 outfile"); close(fd); _exit(1); }
                close(fd);
            }

            /* close all pipe fds in child */
            for (int j = 0; j < cmd_count - 1; ++j) {
                close(pipes[j][0]);
                close(pipes[j][1]);
            }

            /* exec the command (argv starts at arglist[cmd_start[i]]) */
            execvp(arglist[cmd_start[i]], &arglist[cmd_start[i]]);
            /* if execvp returns, it's an error */
            fprintf(stderr, "exec failed for '%s': %s\n", arglist[cmd_start[i]], strerror(errno));
            _exit(127);
        } else {
            /* parent */
            pids[i] = pid;
        }
    }

    /* parent closes all pipe fds */
    for (int j = 0; j < cmd_count - 1; ++j) {
        close(pipes[j][0]);
        close(pipes[j][1]);
    }

    if (!background) {
        /* Wait for all children, but capture exit status of the last stage */
        int status = 0;
        for (int i = 0; i < cmd_count; ++i) {
            int s;
            if (waitpid(pids[i], &s, 0) < 0) {
                perror("waitpid");
                /* continue to wait remaining children */
            } else {
                status = s; /* at end of loop 'status' holds last child's status */
            }
        }
        if (WIFEXITED(status)) return WEXITSTATUS(status);
        if (WIFSIGNALED(status)) return 128 + WTERMSIG(status); /* common convention */
        return status; /* fallback raw status */
    } else {
        /* background: register first PID (pipeline leader) and return 0 */
        add_bg_job(pids[0], arglist[cmd_start[0]]);
        printf("[Background] PID: %d\n", (int)pids[0]);
        return 0;
    }
}

