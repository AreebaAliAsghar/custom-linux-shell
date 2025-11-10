#include "shell.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <stddef.h>   // for NULL
#include <string.h>  // for bzero (POSIX)
#define _GNU_SOURCE
#include <readline/readline.h>
#include <readline/history.h>
#include <ctype.h> // isspace()

#define MAX_BLOCK_LINES 50

// Readline completion 
char **myshell_completion(const char *text, int start, int end) {
    rl_attempted_completion_over = 0;
    (void)start;
    (void)end;
    return rl_completion_matches(text, rl_filename_completion_function);
}

char* read_cmd(char* prompt, FILE* fp) {
    rl_attempted_completion_function = myshell_completion;
    rl_bind_key('\t', rl_complete);
    (void)fp;
    return readline(prompt);
}

// History (manual + readline) 
char *history[HISTORY_SIZE];
int history_count = 0;

void add_to_history(const char *cmd) {
    if (!cmd || !*cmd) return;
    char *copy = strdup(cmd);
    if (!copy) return;
    if (history_count < HISTORY_SIZE) {
        history[history_count++] = copy;
    } else {
        free(history[0]);
        for (int i = 1; i < HISTORY_SIZE; i++) history[i - 1] = history[i];
        history[HISTORY_SIZE - 1] = copy;
    }
}

void show_history(void) {
    for (int i = 0; i < history_count; i++)
        printf("%d  %s\n", i + 1, history[i]);
}

// For re-execution of command, get index of that command from the history array
char* get_history_command(int index) {
    if (index < 1 || index > history_count) {
        printf("Invalid history index: %d\n", index);
        return NULL;
    }
    return strdup(history[index - 1]);
}


// Tokenize 
char** tokenize(char* cmdline) {
    if (cmdline == NULL || cmdline[0] == '\0' || cmdline[0] == '\n') return NULL;

    char** arglist = (char**)malloc(sizeof(char*) * (MAXARGS + 1));
    for (int i = 0; i < MAXARGS + 1; i++) {
        arglist[i] = (char*)malloc(sizeof(char) * ARGLEN);
        bzero(arglist[i], ARGLEN);
    }

    char* cp = cmdline;
    char* start;
    int len;
    int argnum = 0;

    while (*cp != '\0' && argnum < MAXARGS) {
        while (*cp == ' ' || *cp == '\t') cp++;
        if (*cp == '\0') break;
        start = cp;
        len = 1;
        while (*++cp != '\0' && !(*cp == ' ' || *cp == '\t')) len++;
        strncpy(arglist[argnum], start, len);
        arglist[argnum][len] = '\0';
        argnum++;
    }

    if (argnum == 0) {
        for (int i = 0; i < MAXARGS + 1; i++) free(arglist[i]);
        free(arglist);
        return NULL;
    }

    arglist[argnum] = NULL;
    return arglist;
}

//Builtins 
extern bg_job bg_jobs[]; /* declared in execute.c */
extern int bg_count;     /* declared in execute.c */
void reap_bg_jobs(void); /* prototype (implemented in execute.c) */

int handle_builtin(char **arglist) {
    if (arglist == NULL || arglist[0] == NULL) return 0;

    if (strcmp(arglist[0], "exit") == 0) {
        printf("Exiting shell...\n");
        exit(0);
    } else if (strcmp(arglist[0], "cd") == 0) {
        if (arglist[1] == NULL) {
            const char *home = getenv("HOME");
            if (home == NULL) home = "/";
            if (chdir(home) != 0) perror("cd failed");
        } else {
            if (chdir(arglist[1]) != 0) perror("cd failed");
        }
        return 1;
    } else if (strcmp(arglist[0], "help") == 0) {
        printf("Built-in commands:\n");
        printf("  cd <dir>   - change directory\n");
        printf("  help       - display this help message\n");
        printf("  jobs       - show job control status\n");
        printf("  set        - list the shell variables\n");
        printf("  exit       - exit the shell\n");
        return 1;
    } else if (strcmp(arglist[0], "jobs") == 0) {
        reap_bg_jobs();
        if (bg_count == 0) {
            printf("No background jobs.\n");
        } else {
            for (int i = 0; i < bg_count; i++)
                printf("[%d] PID: %d CMD: %s\n", i + 1, bg_jobs[i].pid, bg_jobs[i].command);
        }
        return 1;
    } else if (strcmp(arglist[0], "history") == 0) {
        show_history();
        return 1;
    } else if (strcmp(arglist[0], "set") == 0) {
        print_variables();
        return 1;
    }
    return 0; // not a builtin 
}


// Helpers for multitasking and trimming 
char *trim_whitespace(char *str) {
    if (!str) return str;
    while (isspace((unsigned char)*str)) str++;
    if (*str == 0) return str;
    char *end = str + strlen(str) - 1;
    while (end > str && isspace((unsigned char)*end)) end--;
    *(end + 1) = '\0';
    return str;
}

int check_background(char *cmd) {
    if (!cmd) return 0;
    int len = strlen(cmd);
    if (len > 0 && cmd[len - 1] == '&') {
        cmd[len - 1] = '\0';
        trim_whitespace(cmd);
        return 1;
    }
    return 0;
}

/* ---------------- if-then-else-fi handling ----------------
   Reads subsequent lines with prompt "> " until "fi". Stores 'then' lines and optional 'else' lines.
   Executes condition with execute(..., 0) and runs then/else accordingly.
*/
int handle_if_block(char *first_line) {
    if (!first_line) return -1;

    // extract condition after "if" 
    char *rest = first_line + 2; // points after "if" 
    while (*rest && isspace((unsigned char)*rest)) rest++; // Skip any spaces/tabs between if and the condition expression.
    char *if_cmd;
     if (rest != NULL) {
          if_cmd = strdup(rest);
      } else {
          if_cmd = strdup("");
      }

    if_cmd = trim_whitespace(if_cmd); // if_cmd is a null-terminated string that holds the condition command to run

    // arrays to hold then/else lines ---> Temporary buffers to collect the lines between then ... else ... fi
    char *then_block[MAX_BLOCK_LINES + 1];
    char *else_block[MAX_BLOCK_LINES + 1];
    int then_count = 0, else_count = 0;
    int in_else = 0;

    // read lines using readline so editing/history works well 
    while (1) {
        char *line = readline("> ");
        if (line == NULL) {
            // EOF (Ctrl+D) while reading block -> treat as end 
            break;
        }
        char *trim = trim_whitespace(line);
        if (strlen(trim) == 0) { free(line); continue; } // Ignore blank lines in the block.

        if (strncmp(trim, "then", 4) == 0 && (trim[4] == '\0' || isspace((unsigned char)trim[4]))) {
            free(line);
            continue; /* marker only */
        }
        if (strncmp(trim, "else", 4) == 0 && (trim[4] == '\0' || isspace((unsigned char)trim[4]))) {
            in_else = 1;// setting flag
            free(line);
            continue;
        }
        if (strncmp(trim, "fi", 2) == 0 && (trim[2] == '\0' || isspace((unsigned char)trim[2]))) {
            free(line);
            break;
        }

        // Non-marker lines are copied into the appropriate buffer. We strdup() because readline() gives us a buffer we must free — we want persistent copies.
        if (!in_else) {
            if (then_count < MAX_BLOCK_LINES) then_block[then_count++] = strdup(trim);
        } else {
            if (else_count < MAX_BLOCK_LINES) else_block[else_count++] = strdup(trim);
        }
        free(line);
    }
   
    then_block[then_count] = NULL;
    else_block[else_count] = NULL;

    // Execute the if condition using your execute() 
    int exit_code = 1; // default failure if something goes wrong 
    char **cond_args = tokenize(if_cmd);
    if (cond_args) {
        // execute returns the exit code when background==0 (see execute.c) 
        exit_code = execute(cond_args, 0); // execute() return 0 on success and nonzero on failure. That value is used as exit_code
        for (int i = 0; cond_args[i] != NULL; i++) free(cond_args[i]);
        free(cond_args);
    } else {
        /* empty condition => treat as failure */
        exit_code = 1;
    }

    // run appropriate block 
    char **block_args = NULL;
    if (exit_code == 0) { //success of if block --> run then block
        for (int i = 0; i < then_count; i++) {
            block_args = tokenize(then_block[i]);//tokenizing command of then block
            if (block_args) { //if not empty 
                if (!handle_builtin(block_args)) {// check that command is built-in & external
                    execute(block_args, 0);
                }
                for (int j = 0; block_args[j] != NULL; j++) free(block_args[j]);
                free(block_args);
            }
            free(then_block[i]);
        }
    } else {
        for (int i = 0; i < else_count; i++) {
            block_args = tokenize(else_block[i]);
            if (block_args) {
                if (!handle_builtin(block_args)) {
                    execute(block_args, 0);
                }
                for (int j = 0; block_args[j] != NULL; j++) free(block_args[j]);
                free(block_args);
            }
            free(else_block[i]);
        }
    }

    free(if_cmd);
    return exit_code;
}
// Shell variables
shell_var *var_head = NULL;

int set_variable(const char *name, const char *value) {
    shell_var *cur = var_head;
    while (cur) {
        if (strcmp(cur->name, name) == 0) {
            free(cur->value);
            cur->value = strdup(value);
            return 0;
        }
        cur = cur->next;
    }
    shell_var *new_var = malloc(sizeof(shell_var));
    new_var->name = strdup(name);
    new_var->value = strdup(value);
    new_var->next = var_head;
    var_head = new_var;
    return 0;
}

char* get_variable(const char *name) {
    shell_var *cur = var_head;
    while (cur) {
        if (strcmp(cur->name, name) == 0) return cur->value;
        cur = cur->next;
    }
    return NULL;
}

void print_variables(void) {
     shell_var *cur = var_head; 
     while (cur) {
           printf("%s=%s\n", cur->name, cur->value);
           cur = cur->next; }
}

void expand_variables(char **arglist) {
    for (int i = 0; arglist[i] != NULL; i++) {
        char *arg = arglist[i];
        if (arg[0] == '$' && strlen(arg) > 1) {
            char *val = get_variable(arg + 1);
            if (val) {
                free(arglist[i]);
                arglist[i] = strdup(val);
            } else {
                free(arglist[i]);
                arglist[i] = strdup(""); // undefined var -> empty string
            }
        }
    }
}

