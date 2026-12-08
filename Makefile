CC ?= gcc
CFLAGS ?= -O2 -Wall
BIN = obsidian
SRC = src/lexer.c src/parser.c src/interp.c src/main.c

all: $(BIN)

$(BIN): $(SRC) src/obsidian.h
	$(CC) $(CFLAGS) -o $(BIN) $(SRC)

clean:
	rm -f $(BIN)

test: $(BIN)
	./$(BIN) examples/hello.obs
	./$(BIN) examples/fib.obs
	./$(BIN) examples/collections.obs

.PHONY: all clean test
