CC      ?= gcc
CFLAGS  ?= -std=c11 -D_GNU_SOURCE -O2 -Wall -Wextra -Wno-unused-parameter -Isrc
LDFLAGS ?= -Llib -lraylib -lm -lpthread -ldl -lrt -lX11

# 3D build: main3d + sim3d + render3d + the shared sim/kepler solver and
# body catalogue (the rest of sim/ is 2D-only and excluded).
SRC := src/main3d.c $(wildcard src/sim3d/*.c) $(wildcard src/render3d/*.c) \
       $(wildcard src/core/*.c) $(wildcard src/assets/*.c) src/sim/kepler.c
OBJ := $(SRC:.c=.o)
BIN := bin/solar-explorer-3d

.PHONY: all clean run test

all: $(BIN)

$(BIN): $(OBJ) | bin
	$(CC) $(OBJ) -o $@ $(LDFLAGS)

bin:
	mkdir -p bin

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

run: $(BIN)
	LD_LIBRARY_PATH=lib ./$(BIN)

# 3D physics self-checks: sim3d core + the shared kepler solver.
TEST_BIN := bin/test_physics3d
TEST_SRC := $(wildcard src/sim3d/*.c) src/sim/kepler.c
TEST_OBJ := $(TEST_SRC:.c=.o) tests/test_physics3d.o

$(TEST_BIN): $(TEST_OBJ) | bin
	$(CC) $(TEST_OBJ) -o $@ -lm

test: $(TEST_BIN)
	./$(TEST_BIN)

clean:
	rm -f $(OBJ) tests/test_physics3d.o
	rm -rf bin
