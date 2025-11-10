#include "shell.h"
#include <readline/readline.h>
#include <readline/history.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>

int handle_if_block(char *first_line);

int main() {
    char *cmdline;      // raw command entered by user
    char **arglist;     // tokenized command arguments

    while ((cmdline = read_cmd(PROMPT, stdin)) != NULL) {
        // Split by ';' for command chaining
        char *command = strtok(cmdline, ";");
        while (command != NULL) {
            command = trim_whitespace(command);
            if (*command == '\0') { 
                command = strtok(NULL, ";"); 
                continue; 
            }

            int background = check_background(command);

            // Handle history re-execution (!n)
            if (command[0] == '!') {
                int index = atoi(command + 1);
		char *retrieved = get_history_command(index);
		if (!retrieved) { command = strtok(NULL, ";"); continue; }
		printf("Re-executing: %s\n", retrieved);

		// Instead of freeing 'command', just assign a copy
		free(cmdline);   // free previous cmdline to avoid leak
		cmdline = strdup(retrieved);
		command = cmdline;

           }

            add_to_history(command);
            add_history(command);

            // Handle if-then-else blocks
            if (strncmp(command, "if", 2) == 0 && (command[2] == ' ' || command[2] == '\t')) {
                handle_if_block(command);
            } else {
                // FEATURE-8: Shell variables support
                if (strchr(command, '=') && !isspace((unsigned char)command[strcspn(command, "=")])) {
                    // Simple variable assignment VAR=value
                    char *eq = strchr(command, '=');
                    *eq = '\0';
                    char *varname = trim_whitespace(command);
                    char *value = trim_whitespace(eq + 1);
                    set_variable(varname, value);
                } else if ((arglist = tokenize(command)) != NULL) {
                    expand_variables(arglist);      // expand $VARNAME
                    if (!handle_builtin(arglist)) {
                        execute(arglist, background);
                    }
                    // Free tokenized arglist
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

