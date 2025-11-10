#ifndef SHELL_H
#define SHELL_H

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <errno.h>

#define MAX_LEN 512
#define MAXARGS 10
#define ARGLEN 30
#define PROMPT "FCIT> "
#define HISTORY_SIZE 20

/* Background job structure and limits */
#define MAX_BG 100
typedef struct {
    pid_t pid;
    char command[256];
} bg_job;

/* Background job storage (defined in execute.c) */
extern bg_job bg_jobs[MAX_BG];
extern int bg_count;

/* Background job functions (implemented in execute.c) */
void add_bg_job(pid_t pid, const char *cmd);
void reap_bg_jobs(void);

/* History functions */
void add_to_history(const char *cmd);
void show_history(void);
char* get_history_command(int index);

char *trim_whitespace(char *str);
int check_background(char *cmd);
/* Function prototypes */
char* read_cmd(char* prompt, FILE* fp);
char** tokenize(char* cmdline);
/* execute now accepts a background flag (0=foreground, 1=background) */
int execute(char** arglist, int background);
int handle_builtin(char **arglist);

// shell.h 
typedef struct shell_var {
    char *name;
    char *value;
    struct shell_var *next;
} shell_var;

/* head of the linked list of variables */
extern shell_var *var_head;

/* functions for variable handling */
int set_variable(const char *name, const char *value);
char* get_variable(const char *name);
void print_variables(void);
void expand_variables(char **arglist);

#endif // SHELL_H
