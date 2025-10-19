CC = gcc
CFLAGS = -Wall -Wextra -g -Iinclude
SRC = src/main.c src/execute.c src/shell.c
BIN = bin/myshell

.PHONY: all clean run

# Default target
all: $(BIN)

# Link object files into final binary
$(BIN): $(SRC)
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -o $@ $(SRC)

# Run the shell
run: $(BIN)
	./$(BIN)

# Remove compiled binary
clean:
	rm -f $(BIN)

