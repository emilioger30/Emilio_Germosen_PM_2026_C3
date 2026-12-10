CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -Isrc
LDFLAGS = -lpdcurses
PDCURSES_DIR = C:/pdcurses
CFLAGS += -I$(PDCURSES_DIR) -I$(PDCURSES_DIR)/wincon
LDFLAGS += -L$(PDCURSES_DIR)/wincon

GAME_SRC = src/main.c src/board.c src/pieces.c src/moves.c src/game.c src/ai.c src/history.c src/interface.c
TEST_SRC = tests/test_main.c src/board.c src/pieces.c src/moves.c src/history.c src/game.c src/ai.c

all: build/ajedrez.exe

build/ajedrez.exe: $(GAME_SRC)
	@if not exist build mkdir build
	$(CC) $(CFLAGS) -o $@ $(GAME_SRC) $(LDFLAGS)

test: build/tests.exe
	./build/tests.exe

build/tests.exe: $(TEST_SRC)
	@if not exist build mkdir build
	$(CC) $(CFLAGS) -o $@ $(TEST_SRC)

clean:
	@if exist build rmdir /s /q build

