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

