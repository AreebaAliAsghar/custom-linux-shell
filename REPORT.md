# REPORT – Feature 1: The Base Shell
**Course:** Operating Systems  
**Assignment:** Programming Assignment 03  
**Roll Number:** BSDSF23M029

---

## Overview
This feature implements a basic interactive shell (`myshell`) that can:
1. Display a prompt (`FCIT>`).
2. Read user commands.
3. Tokenize input into arguments.
4. Execute external commands via `fork()` and `execvp()`.
5. Wait for child processes to complete.
6. Exit cleanly on `Ctrl+D` or `exit`.

---

## Implementation Files
| File | Description |
|------|--------------|
| `include/shell.h` | Header with macros, constants, and function prototypes. |
| `src/main.c` | Entry point. Reads commands and controls flow. |
| `src/shell.c` | Contains `read_cmd()` and `tokenize()` implementations. |
| `src/execute.c` | Handles process creation and execution using `fork()` and `execvp()`. |
| `Makefile` | Builds `bin/myshell` using GCC. |

---

## Compilation & Execution
```bash
make          # Compile project
./bin/myshell # Run shell

# REPORT – Feature 2: Built-in Commands  
---

## Overview
In **Feature 2**, the shell was enhanced to support **built-in commands** that execute within the shell process itself rather than as external programs.  
Unlike external commands (which require creating child processes using `fork()` and `execvp()`), built-in commands are handled directly in the shell’s main process because they modify the shell’s own environment (like changing directories or exiting).

---

## Objectives
1. Understand the difference between **parent** and **child** processes.  
2. Implement internal commands that must not be executed via `execvp()`.  
3. Modify the main shell loop to first check for built-ins before executing external commands.  
4. Practice **Git branching**, **tagging**, and **releases**.

---

## Implemented Built-in Commands
| Command | Description | System Call / Function Used |
|----------|--------------|-----------------------------|
| `cd <dir>` | Changes the current working directory. If no directory is given, goes to the user’s home directory. | `chdir()` |
| `help` | Displays a list of built-in commands supported by the shell. | `printf()` |
| `jobs` | Placeholder command; prints “Job control not yet implemented.” | `printf()` |
| `exit` | Exits the shell gracefully. | `exit()` |

---

## Implementation Details
### 🔹 1. New Function Added
A new function `handle_builtin()` was added in `src/shell.c`:
```c
int handle_builtin(char **arglist) {
    if (arglist[0] == NULL) return 0;

    if (strcmp(arglist[0], "cd") == 0) {
        if (arglist[1] == NULL) {
            const char *home = getenv("HOME");
            if (home == NULL) home = "/";
            if (chdir(home) != 0)
                perror("cd failed");
        } else if (chdir(arglist[1]) != 0)
            perror("cd failed");
        return 1;
    }

    if (strcmp(arglist[0], "help") == 0) {
        printf("Built-in commands:\n");
        printf("  cd <dir>   - change directory\n");
        printf("  help       - display this help message\n");
        printf("  jobs       - show job control status (not implemented yet)\n");
        printf("  exit       - exit the shell\n");
        return 1;
    }

    if (strcmp(arglist[0], "jobs") == 0) {
        printf("Job control not yet implemented.\n");
        return 1;
    }

    if (strcmp(arglist[0], "exit") == 0) {
        printf("Exiting shell...\n");
        exit(0);
    }

    return 0; // Not a built-in command
}
```
# REPORT – Feature 3: Command History 
---

## Overview
In **Feature 3**, the shell was enhanced with **command history functionality**.  
This allows users to:
1. View recently executed commands using the `history` built-in command.  
2. Re-execute previous commands using the **`!n` syntax**, where `n` is the history number.  

This feature introduces persistent memory in the shell by storing the user’s command inputs during execution, demonstrating the use of **arrays**, **string manipulation**, and **dynamic memory allocation** in C.

---

## Objectives
1. Store the last 20 commands entered by the user.  
2. Display the list of stored commands using a new built-in command `history`.  
3. Re-execute previously executed commands using the `!n` syntax.  
4. Handle invalid or out-of-range history indices gracefully.  
5. Practice Git branching and tagging for this new feature.

---

## Implementation Details

### 1. Data Structure for History
A simple array-based storage was used to maintain command history.
```c
#define HISTORY_SIZE 20
char *history[HISTORY_SIZE];
int history_count = 0;
```
Stores up to 20 most recent commands.

When full, the oldest command is removed to make space for new ones.
### 2. Functions added in shell.c
```c
void add_to_history(const char *cmd);
void show_history(void);
char* get_history_command(int index);
```
### 3 . Modification in main.c
Modifications in main.c

The main loop was updated to handle both history and !n:

After reading a command, it is added to history using add_to_history().

Before tokenization, the shell checks if the command starts with '!':

Extracts the command index using atoi(cmdline + 1).

Fetches the corresponding command string using get_history_command().

Replaces the current cmdline with the retrieved one and executes it normally.
