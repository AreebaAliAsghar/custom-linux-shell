#include "shell.h"
#include <stdlib.h>   // for exit()

int execute(char* arglist[]) {// Parameter = Tokenize list, Returns an integer status code (usually 0 for success, nonzero for errors).
    int status;// Stores exit status of CHILD process
    int cpid = fork(); // Creates a child process by duplicating current 

    switch (cpid) {
        case -1:// fork() = -1 (If fork failed)
            perror("fork failed");
            exit(1);
        case 0: // Child process
            execvp(arglist[0], arglist); // replaces the child process with the program the user wants to run --> looks for the command in the system’s PATH
            perror("Command not found"); // This line runs only if execvp fails
            exit(1); // Child returns with exit status = 1
        default: // Parent process
            waitpid(cpid, &status, 0);
            // printf("Child pid:%d exited with status %d\n", cpid, status >> 8);
            return 0;
    }
}
