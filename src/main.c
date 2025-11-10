#include "shell.h"
#include <readline/readline.h>
#include <readline/history.h>

int handle_if_block(char *first_line);

int main() {
    char *cmdline; // Stores the raw command entered by user
    char **arglist; // Stores tokenized command arg

    while ((cmdline = read_cmd(PROMPT, stdin)) != NULL) {
        // Split by ';' for command chaining
        char *command = strtok(cmdline, ";");// strtok()--> split on basis of delimiter & replace delimeter with NULL terminator
        while (command != NULL) {
            command = trim_whitespace(command);
            if (*command == '\0') {//if 1st command is NULL-->skip and move to nxt command separated by delimeter
                command = strtok(NULL, ";");//used to move to the nxt cmd
                continue;
            }

            int background = check_background(command);//return 1 if bg cmd

            // Handle history re-execution (!n)
            if (command[0] == '!') {
                int index = atoi(command + 1);//Convert string after '!' to int
                char *retrieved = get_history_command(index);
                if (!retrieved) { command = strtok(NULL, ";"); continue; }
                printf("Re-executing: %s\n", retrieved);
                free(command);
                command = retrieved;
            }

            add_to_history(command);//add commands to manual history array
            add_history(command);//add commands to READLINE's built-ins history
	    if(strncmp(command, "if", 2) == 0 && (command[2] == ' ' || command[2] == '\t')){
		handle_if_block(command);
	    } else {
            if ((arglist = tokenize(command)) != NULL) {
                if (!handle_builtin(arglist)) {
                    execute(arglist, background); // <-- pass background flag
                }
                // free arglist
                for (int i = 0; arglist[i] != NULL; i++) free(arglist[i]);
                free(arglist);
            }
	}
            command = strtok(NULL, ";");
        }
        free(cmdline);
    }

    printf("\nShell exited.\n");
    return 0;
}

