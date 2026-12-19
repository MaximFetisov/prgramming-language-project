# Pacman (C11 + SDL2)
CC      ?= cc
STD     := -std=c11
WARN    := -Wall -Wextra -Wpedantic -Wshadow
OPT     ?= -O2 -g

SDL_CFLAGS := $(shell pkg-config --cflags sdl2 2>/dev/null || sdl2-config --cflags 2>/dev/null)
SDL_LIBS   := $(shell pkg-config --libs sdl2 2>/dev/null || sdl2-config --libs 2>/dev/null)

BUILD := build
SRCS  := src/map.c src/pathfind.c src/game.c src/font.c src/render.c src/main.c
OBJS  := $(patsubst src/%.c,$(BUILD)/%.o,$(SRCS))

CFLAGS += $(STD) $(WARN) $(OPT) $(SDL_CFLAGS) -MMD -MP
LDLIBS += $(SDL_LIBS) -lm

.PHONY: all run clean gdb

all: $(BUILD)/pacman

$(BUILD)/pacman: $(OBJS)
	$(CC) $^ $(LDLIBS) -o $@

$(BUILD)/%.o: src/%.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD):
	mkdir -p $@

run: all
	./$(BUILD)/pacman

gdb: OPT := -O0 -g3
gdb: clean $(BUILD)/pacman
	gdb -q ./$(BUILD)/pacman

clean:
	rm -rf $(BUILD)

-include $(OBJS:.o:.d)
