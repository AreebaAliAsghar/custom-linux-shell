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
```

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

# REPORT – Feature 4: Tab Completion with GNU Readline

**Course:** Operating Systems  
**Assignment:** Programming Assignment 03  
**Roll Number:** BSDSF23M029  

---

## Overview

This feature integrates the **GNU Readline library** into the custom shell to replace the old manual input routine.  
Readline provides advanced, user-friendly input features such as:

- Command-line editing (use of arrow keys, Ctrl shortcuts)
- Command history navigation with the ↑ and ↓ keys
- Automatic tab completion for commands and file names
- Built-in persistent history management

The base shell logic (reading → tokenizing → executing → clean-up) remains the same; only the input and history handling mechanisms are modernized.

---

## Implementation Details

### 1. Files Modified

| File | Description |
|------|-------------|
| `src/shell_v4.c` | Introduced Readline-based `read_cmd()` and `myshell_completion()` for tab completion and integrated `add_history()` from GNU Readline |
| `src/main.c` | Retains main shell loop; now relies on the Readline-based `read_cmd()` |
| `Makefile` | Updated linker flags to include `-lreadline` |

---

### 2. Major Code Changes

#### Replaced `read_cmd()` with Readline

```c
#include <readline/readline.h>
#include <readline/history.h>

char* read_cmd(char* prompt, FILE* fp) {
    rl_bind_key('\t', rl_complete);     // Enable default tab completion
    char *cmdline = readline(prompt);
    if (cmdline && *cmdline) {
        add_history(cmdline);           // Add to Readline's internal history
    }
    return cmdline;                     // Free in main loop
}
// Custom Completion Function
char **myshell_completion(const char *text, int start, int end) {
    (void)start; (void)end;             // Parameters required by API
    rl_attempted_completion_over = 0;
    return rl_completion_matches(text, rl_filename_completion_function);
}

```
MakeFile Update

```bash
gcc -Wall -Wextra -g -Iinclude -o bin/myshell \
    src/main.c src/execute.c src/shell_v4.c -lreadline
```

# REPORT – Feature 5: I/O redirection & pipes 

---

## Overview

Feature 5 adds support for shell input/output redirection (< and >) and pipes (|).
This lets users:

Redirect a command’s input from a file: cmd < infile

Redirect a command’s output to a file: cmd > outfile

Chain commands using a pipe so the left command’s stdout becomes the right command’s stdin: cmd1 | cmd2

Use multiple chained pipes: cmd1 | cmd2 | cmd3 (implementation-dependent; described below)

This feature exercises file descriptor manipulation (dup2), files (open), POSIX pipes, process creation (fork) and synchronization (waitpid).

### File Changed

Files changed

src/execute.c — replaced the simple fork/exec/wait with a version that:

Parses tokens for <, >, and |.

Builds per-stage command arguments and optional infile/outfile.

Creates n-1 pipes for n commands.

Forks n children, wires up dup2() for stdin/stdout and for file redirection.

Closes unused FDs in parent and children, then waits for children.

No changes were necessary to main.c, shell.c (tokenize/readline), or shell.h (execute signature unchanged).

## **Feature 6: Command Chaining and Background Execution**

### **Concepts Covered**
- Process Management  
- Job Control  
- Zombie Processes  
- `waitpid()` with `WNOHANG`  
- Parsing and Command Handling  

---

### **Objective**
This feature adds **multitasking capabilities** to the custom shell by implementing:
1. **Command Chaining (`;`)** — allowing multiple commands to run sequentially in one line.
2. **Background Execution (`&`)** — enabling commands to run concurrently in the background without blocking the shell.

---

### **Implementation Details**

#### **1. Command Chaining (`;`)**
- The shell input line is split into separate commands using the `;` delimiter.
- Each command is trimmed for whitespace and executed sequentially.
- The shell waits for each command to finish before executing the next.
- Example:
  ```bash
  echo "First"; sleep 2; echo "Second"
  ```
#### 2. Background Execution (&)

- If a command ends with &, it is executed in the background.

- The shell immediately returns to the prompt without waiting for it to complete.

- The parent process does not call waitpid() for these background tasks.

- Each background job’s PID and command are stored in a background jobs list (bg_jobs[]).
# Feature 7: If-Then-Else-Fi Handling

**Concepts Covered:** Control Flow, String Parsing, Command Execution, Readline, History  

**Objective:** Implement support for shell-style `if-then-else-fi` blocks, allowing conditional execution of commands based on the success of a test command.

---

## Implementation Steps

1. **Branch Setup:**
   - Completed `feature-if-then-else` branch.
   - Merged into `main` before creating further features.

2. **Command Parsing:**
   - Detect commands starting with `if`.
   - Extract the condition following the `if` keyword.
   - Read subsequent lines until `fi` using `readline()` to allow user editing and history.

3. **Block Separation:**
   - Identify `then` and `else` markers.
   - Store lines between `then` and `else` in a `then_block`.
   - Store lines between `else` and `fi` in an `else_block`.

4. **Execution:**
   - Tokenize the condition command using `tokenize()`.
   - Execute the condition in foreground using `execute(..., 0)`.
   - If the exit code is `0` → run `then_block`.
   - Otherwise → run `else_block`.
   - Free all dynamically allocated memory for lines and tokens.

5. **Integration with Shell:**
   - Modify `main()` to call `handle_if_block()` when a command starts with `if`.
   - Ensure proper handling of command chaining (`;`) and background execution (`&`).

---

## Example Usage

```bash
FCIT> if ls /tmp
> then
> echo "tmp exists"
> else
> echo "tmp missing"
> fi
tmp exists
```
# Feature 8: Shell Variables (v8)

**Concepts Covered:**  
- Data Structures (Linked Lists)  
- String Manipulation  
- Parsing  
- Memory Management  

**Objective:**  
Add support for shell variables, allowing users to create, use, modify, and display variables in the shell. Variables can be assigned, expanded, and listed using the built-in `set` command.

---

## 1. Variable Storage

- **Data Structure:** Linked list of `shell_var` nodes:
  - `name` → variable name (string)  
  - `value` → variable value (string)  
  - `next` → pointer to the next variable
- `var_head` points to the start of the linked list.

**Advantages:**  
- Easy insertion and lookup.
- Simple dynamic memory management.

---

## 2. Variable Assignment

- **Syntax:** `VARNAME=value` (no spaces around `=`).  
- **Implementation:**
  1. Detect assignment before tokenization:
     ```c
     if (strchr(command, '=') && !isspace((unsigned char)command[strcspn(command, "=")])) {
         char *eq = strchr(command, '=');
         *eq = '\0';
         char *varname = trim_whitespace(command);
         char *value = trim_whitespace(eq + 1);
         set_variable(varname, value);
     }
     ```
  2. `set_variable()` inserts a new node or updates an existing variable.

- **Example:**
  ```bash
  FCIT> MSG="Hello, World!"
  ```
