CC = gcc
CFLAGS = -Wall -Wextra -g -Iinclude
LDFLAGS = -lreadline

SRC = src/main.c src/execute.c src/shell_v4.c
OBJ = $(SRC:.c=.o)

all: bin/myshell

bin/myshell: $(SRC)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

clean:
	rm -rf bin/myshell

