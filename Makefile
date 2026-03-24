CC = gcc
CFLAGS = -std=c11 -O3 -march=native -Wall -Wextra -Werror -D_GNU_SOURCE
LDFLAGS = -lpthread

SRC_DIR = src
OBJ_DIR = obj
BIN = grepx

SRCS = $(wildcard $(SRC_DIR)/*.c)
OBJS = $(SRCS:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o)

ifeq ($(OS),Windows_NT)
    MKDIR = mkdir
    RM = rmdir /s /q
    DEL = del /q
    BIN = grepx.exe
    FIX_PATH = $(subst /,\,$1)
else
    MKDIR = mkdir -p
    RM = rm -rf
    DEL = rm -f
    BIN = grepx
    FIX_PATH = $1
endif

$(BIN): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c -o $@ $<

$(OBJ_DIR):
	$(MKDIR) $(OBJ_DIR)

clean:
ifeq ($(OS),Windows_NT)
	if exist $(OBJ_DIR) $(RM) $(OBJ_DIR)
	if exist $(BIN) $(DEL) $(BIN)
else
	$(RM) $(OBJ_DIR) $(BIN)
endif

test: all
	./tests/run_tests.sh

asan: CFLAGS += -fsanitize=address -g
asan: LDFLAGS += -fsanitize=address
asan: clean all

bench: all
	./scripts/bench.sh

.PHONY: all clean test asan bench
