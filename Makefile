# ── Configuration ──────────────────────────────────────
# BUILD_TYPE is read from the environment; defaults to debug
BUILD_TYPE ?= debug

CC      := cc
NAME    := sirius
SRC_DIR := src
OBJ_DIR := obj/$(BUILD_TYPE)
BIN_DIR := bin/$(BUILD_TYPE)

# Recursive: every .c under src/, at any nesting depth.
# (POSIX tools are already a build dependency via clean's rm, so
#  using find here adds no new requirement to the environment.)
SRC  := $(shell find $(SRC_DIR) -name '*.c')
OBJ  := $(SRC:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o)
DEP  := $(OBJ:.o=.d)

CFLAGS := -std=c23 -Wall -Wextra -I$(SRC_DIR) -MMD -MP

# ── Platform: only what truly differs per OS ────────────
# The compiler (CC, above) is the same everywhere. What changes is the
# linker line and the executable's file name. The rest is wishful thinking.
ifeq ($(OS),Windows_NT)
  PLATFORM := windows
  EXT      := .exe
else
  UNAME_S := $(shell uname -s)
  ifeq ($(UNAME_S),Darwin)
    PLATFORM := macos
  else ifeq ($(UNAME_S),Linux)
    PLATFORM := linux
  else
    $(error Unsupported platform: $(UNAME_S))
  endif
endif

LDFLAGS_windows := -lopengl32 -lgdi32 -lwinmm
LDFLAGS_macos   := -framework OpenGL -framework Cocoa -framework IOKit \
                   -framework CoreAudio -framework CoreVideo -framework QuartzCore
LDFLAGS_linux   := -lGL -lX11 -lXcursor -lXrandr -lXi -lm -lpthread -ldl -lrt

LDFLAGS := -L$(SRC_DIR)/lib/$(PLATFORM) -lraylib $(LDFLAGS_$(PLATFORM))

# ── Flags by build type ────────────────────────────────
ifeq ($(BUILD_TYPE),release)
  CFLAGS += -O2
else ifeq ($(BUILD_TYPE),debug)
  CFLAGS += -g -O0 -DSIRIUS_DEBUG
else
  $(error Invalid BUILD_TYPE: use debug or release)
endif

TARGET := $(BIN_DIR)/$(NAME)$(EXT)

# ── Rules ──────────────────────────────────────────────
all: $(TARGET)

$(TARGET): $(OBJ)
	@mkdir -p $(dir $@)
	$(CC) $(OBJ) $(LDFLAGS) -o $@

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET)

clean:
	rm -rf $(OBJ_DIR)

cleanall:
	rm -rf obj bin

# ── Auto-generated header dependencies ─────────────────
-include $(DEP)

.PHONY: all run clean cleanall
