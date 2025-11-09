#include "shell.h"
#include <stddef.h>   // for NULL
#include <string.h>  // for bzero (POSIX)
#define _GNU_SOURCE
#include <readline/readline.h>
#include <readline/history.h>
#include <ctype.h> //isspace()
// Feature-4 Replace old read_cmd() with readline()
char **myshell_completion(const char *text, int start, int end) {
    /*
    myshell_completion() uses Readline’s default file-completion engine.
    The line rl_attempted_completion_function = myshell_completion; tells Readline to call it each time you press Tab.
    */
    // If the word is the first in the command, complete from system commands
    rl_attempted_completion_over = 0;
    (void)start;
    (void)end;
    return rl_completion_matches(text, rl_filename_completion_function);
}

char* read_cmd(char* prompt, FILE* fp) {
    rl_attempted_completion_function = myshell_completion;
    rl_bind_key('\t', rl_complete);
    char *cmdline = readline(prompt);
    (void)fp;
    return cmdline; // readline() allocates memory — free() it in main loop
}

char *history[HISTORY_SIZE];
int history_count = 0;

char** tokenize(char* cmdline) { //Takes the command string and breaks it into separate words. Returns an array of strings (char**), i.e., tokens like ["ls", "-l", NULL].
    // Edge case: empty command line
    if (cmdline == NULL || cmdline[0] == '\0' || cmdline[0] == '\n') {
        return NULL;
    }

    char** arglist = (char**)malloc(sizeof(char*) * (MAXARGS + 1)); // Allocates space for each individual token string.
    for (int i = 0; i < MAXARGS + 1; i++) {
        arglist[i] = (char*)malloc(sizeof(char) * ARGLEN);
        bzero(arglist[i], ARGLEN); // Clears memory (bzero) so it starts empty (all '\0').
    }

    char* cp = cmdline;// Pointer to track cmdline 
    char* start; // Marks where each token starts
    int len; // Len of each roken
    int argnum = 0; // Count how many tokens are found

    while (*cp != '\0' && argnum < MAXARGS) { 
        while (*cp == ' ' || *cp == '\t') cp++; // Skip leading whitespace
        
        if (*cp == '\0') break; // Line was only whitespace

        start = cp;
        len = 1;
        while (*++cp != '\0' && !(*cp == ' ' || *cp == '\t')) {
            len++;
        }
        strncpy(arglist[argnum], start, len); // Copies the token from the input string into the next slot in arglist.
        arglist[argnum][len] = '\0'; // Add NULL terminator
        argnum++;
    }

    if (argnum == 0) { // No arguments were parsed
        for(int i = 0; i < MAXARGS + 1; i++) free(arglist[i]);
        free(arglist);
        return NULL;
    }

    arglist[argnum] = NULL;
    return arglist;
}
// Feature-2  implementation 
int handle_builtin(char **arglist) { // returns 1 --> if handle internal(built-in) commands, else return 0 
    if (arglist == NULL || arglist[0] == NULL)
        return 0;

    // exit command 
    if (strcmp(arglist[0], "exit") == 0) {
        printf("Exiting shell...\n");
        exit(0);
    }

    // cd command = change directory 
	// chdir() = It changes the current working directory of the calling process. success = 0, failure = -1 + set errorno
    else if (strcmp(arglist[0], "cd") == 0) {
        if (arglist[1] == NULL) {
            const char *home = getenv("HOME"); // HOME is a standard environment variable that points to your home directory.
            if (home == NULL) home = "/"; // In case HOME is not set then points to root directory using '/'
            if (chdir(home) != 0)// If it succeeds, the process’s current working directory changes immediately.
                perror("cd failed");
        } else { 
            if (chdir(arglist[1]) != 0)
                perror("cd failed");
        }
        return 1;
    }

    // help command
    else if (strcmp(arglist[0], "help") == 0) {
        printf("Built-in commands:\n");
        printf("  cd <dir>   - change directory\n");
        printf("  help       - display this help message\n");
        printf("  jobs       - show job control status\n");
        printf("  exit       - exit the shell\n");
        return 1;
    }

    // jobs command 
    else if (strcmp(arglist[0], "jobs") == 0) {
        /* First reap any finished background jobs so list is up-to-date */
        reap_bg_jobs();
        if (bg_count == 0) {
            printf("No background jobs.\n");
        } else {
            for (int i = 0; i < bg_count; i++) {
                printf("[%d] PID: %d CMD: %s\n", i + 1, bg_jobs[i].pid, bg_jobs[i].command);
            }
        }
        return 1;
    }



   // history command
    else if (strcmp(arglist[0], "history") == 0) {
    	show_history();
	return 1;
   }
    // Not a built-in
    return 0;
}

// Feature -3 Implementation
void add_to_history(const char *cmd) { 
    if (!cmd || !*cmd) return; // !cmd = NULL, !*cmd = '\0'
	// copy points to a new string STORED SEPARATELY	
    char *copy = strdup(cmd); // strdup() allocates memory and duplicates the string cmd. We store this copy, not the original, because the original string will be freed later in main.
    if (!copy) return; // If memory allocation fails (strdup returns NULL), just return.

    if (history_count < HISTORY_SIZE) {
        history[history_count++] = copy;// history_count --> how many commands are currently stored
    } else { // history buffer is full, we need to make room for the new command
        free(history[0]);
        for (int i = 1; i < HISTORY_SIZE; i++)
            history[i - 1] = history[i];
        history[HISTORY_SIZE - 1] = copy; // history[] → an array of pointers to strings (each string = one command)
    }
}

void show_history(void) { // Show commands with their index
    for (int i = 0; i < history_count; i++)
        printf("%d  %s\n", i + 1, history[i]);
}

char* get_history_command(int index) { // Fetches a specific command from history, so the user can re-run it.
    if (index < 1 || index > history_count) {
        printf("Invalid history index: %d\n", index);
        return NULL;
    }
    return strdup(history[index - 1]); // Copying ensures that the caller can safely free or modify it without affecting the stored history.
} 
//Feature-5 Multi-tasking 

// Trim leading/trailing whitespace
char *trim_whitespace(char *str) {//whitespace= space, tab, newline
    while(isspace(*str)) str++; // skip leading spaces
    if(*str == 0) return str;  // empty string

    char *end = str + strlen(str) - 1;
    while(end > str && isspace(*end)) end--;
    *(end+1) = '\0';
    return str;
}

// Check if command ends with '&' and remove it
int check_background(char *cmd) {
    int len = strlen(cmd);
    if(len > 0 && cmd[len - 1] == '&') {
        cmd[len - 1] = '\0';
        trim_whitespace(cmd);
        return 1;
    }
    return 0;
}

