CC     = gcc
CFLAGS = -Wall -Wextra -std=c11 -g

SRC = main.c tracer.c parser.c repl.c
OBJ = $(SRC:.c=.o)
BIN = ptrace

all: $(BIN)

$(BIN): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c $<

clean:
	rm -f $(OBJ) $(BIN)
