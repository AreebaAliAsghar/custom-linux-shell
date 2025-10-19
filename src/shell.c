#include "shell.h"
#include <stddef.h>   // for NULL
#include <string.h>  // for bzero (POSIX)

char* read_cmd(char* prompt, FILE* fp) { //function returns a pointer to the character string (prompt = msg to show to user, fp = stdin)
    printf("%s", prompt);
    char* cmdline = (char*) malloc(sizeof(char) * MAX_LEN); // Dynamically allocates memory for the command line string.
    int c, pos = 0; // c = to store each character read from input, pos = track current position in string

    while ((c = getc(fp)) != EOF) { // read stdin until EOF or User press ENTER, getc()--> read char by char
        if (c == '\n') break;
        cmdline[pos++] = c;
    }

    if (c == EOF && pos == 0) {
        free(cmdline);
        return NULL; // Handle Ctrl+D --> if the user sends an EOF (Ctrl+D) without typing anything
    }
    
    cmdline[pos] = '\0'; // Store NULL at end of the string array (cmdline)
    return cmdline;
}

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
        printf("  jobs       - show job control status (not implemented yet)\n");
        printf("  exit       - exit the shell\n");
        return 1;
    }

    // jobs command (placeholder)
    else if (strcmp(arglist[0], "jobs") == 0) {
        printf("Job control not yet implemented.\n");
        return 1;
    }

    // Not a built-in
    return 0;
}

