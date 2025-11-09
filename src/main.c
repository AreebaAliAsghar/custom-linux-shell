#include "shell.h"
#include <readline/readline.h>
#include <readline/history.h>

int main() {
    char *cmdline;      // Stores the raw command entered by user
    char **arglist;     // Stores the tokenized command arguments
    while ((cmdline = read_cmd(PROMPT, stdin)) != NULL) {
        // Handle history re-execution (!n)
        if (cmdline[0] == '!') {
            int index = atoi(cmdline + 1);  // Convert string after '!' to int
            char *retrieved = get_history_command(index);

            if (retrieved == NULL) {
                // Invalid index (like !99) or no command found — skip iteration
                free(cmdline);
                continue;
            } else {
                printf("Re-executing: %s\n", retrieved);

                // Replace current input line with the retrieved command
                free(cmdline);
                cmdline = retrieved;
            }
        }
        // Add command to history
        add_to_history(cmdline);
        add_history(cmdline);
        // Tokenize the command line into arguments
        if ((arglist = tokenize(cmdline)) != NULL) {
            // Handle built-in commands first
            if (handle_builtin(arglist)) {
                // Built-in handled internally — skip exec
                for (int i = 0; arglist[i] != NULL; i++)
                    free(arglist[i]);
                free(arglist);
                free(cmdline);
                continue;
            }
            // Execute external command
            execute(arglist);
            // Free allocated memory for arguments
            for (int i = 0; arglist[i] != NULL; i++)
                free(arglist[i]);
            free(arglist);
        }
        // Free the command line memory
        free(cmdline);
    }
    printf("\nShell exited.\n");
    return 0;
}

