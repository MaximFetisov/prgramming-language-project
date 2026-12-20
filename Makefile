CC      ?= cc
STD     := -std=c11
WARN    := -Wall -Wextra -Wpedantic -Wshadow
OPT     ?= -O2 -g

SDL_CFLAGS := $(shell pkg-config --cflags sdl2 2>/dev/null || sdl2-config --cflags 2>/dev/null)
SDL_LIBS   := $(shell pkg-config --libs sdl2 2>/dev/null || sdl2-config --libs 2>/dev/null)

BUILD := build
LOGIC := src/map.c src/pathfind.c src/game.c          # без SDL - тестируется отдельно
SRCS  := $(LOGIC) src/font.c src/render.c src/main.c
OBJS  := $(patsubst src/%.c,$(BUILD)/%.o,$(SRCS))

CFLAGS += $(STD) $(WARN) $(OPT) $(SDL_CFLAGS) -MMD -MP
LDLIBS += $(SDL_LIBS) -lm

.PHONY: all run clean gdb debug test test-asan valgrind

all: $(BUILD)/pacman

$(BUILD)/pacman: $(OBJS)
	$(CC) $^ $(LDLIBS) -o $@

$(BUILD)/%.o: src/%.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD):
	mkdir -p $@

run: all
	./$(BUILD)/pacman

TEST_FLAGS := $(STD) $(WARN) -g -Isrc

$(BUILD)/test_pacman: tests/test_main.c $(LOGIC) | $(BUILD)
	$(CC) $(TEST_FLAGS) -O1 $^ -lm -o $@

test: $(BUILD)/test_pacman
	./$(BUILD)/test_pacman

test-asan: tests/test_main.c $(LOGIC) | $(BUILD)
	$(CC) $(TEST_FLAGS) -O1 -fsanitize=address,undefined -fno-omit-frame-pointer $^ -lm -o $(BUILD)/test_asan
	./$(BUILD)/test_asan

valgrind: $(BUILD)/test_pacman
	valgrind --leak-check=full --show-leak-kinds=all --error-exitcode=1 ./$(BUILD)/test_pacman

debug: CFLAGS += -O0 -fsanitize=address,undefined -fno-omit-frame-pointer
debug: LDLIBS += -fsanitize=address,undefined
debug: clean $(BUILD)/pacman

gdb: OPT := -O0 -g3
gdb: clean $(BUILD)/pacman
	gdb -q ./$(BUILD)/pacman

clean:
	rm -rf $(BUILD)

-include $(OBJS:.o=.d)
