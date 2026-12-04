
# ── Configuration ──────────────────────────────────────
# BUILD_TYPE is read from the environment; defaults to debug
BUILD_TYPE ?= debug

NAME    := sirius
SRC_DIR := src
OBJ_DIR := obj/$(BUILD_TYPE)
BIN_DIR := bin/$(BUILD_TYPE)

SRC := $(wildcard $(SRC_DIR)/*.c)
OBJ := $(SRC:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o)

CFLAGS := -std=c23 -Wall -Wextra -I$(SRC_DIR)

# ── Toolchain and linking by platform ─────────────────
ifeq ($(OS),Windows_NT)
  CC      ?= gcc
  EXT     := .exe
  LDFLAGS := -L$(SRC_DIR)/lib/windows -lraylib \
             -lopengl32 -lgdi32 -lwinmm
else
  UNAME_S := $(shell uname -s)
  ifeq ($(UNAME_S),Darwin)
    CC      ?= clang
    EXT     :=
    LDFLAGS := -L$(SRC_DIR)/lib/macos -lraylib \
               -framework OpenGL -framework Cocoa \
               -framework IOKit -framework CoreAudio \
               -framework CoreVideo -framework QuartzCore
  else ifeq ($(UNAME_S),Linux)
    CC      ?= gcc
    EXT     :=
    LDFLAGS := -L$(SRC_DIR)/lib/linux -lraylib \
               -lGL -lX11 -lXcursor -lXrandr -lXi \
               -lm -lpthread -ldl -lrt
  else
    $(error Unsupported platform: $(UNAME_S))
  endif
endif

# ── Flags by build type ────────────────────────────
ifeq ($(BUILD_TYPE),release)
  CFLAGS += -O2 -DNDEBUG
else ifeq ($(BUILD_TYPE),debug)
  CFLAGS += -g -O0 -DDEBUG
else
  $(error Invalid BUILD_TYPE: use debug or release)
endif

TARGET := $(BIN_DIR)/$(NAME)$(EXT)

# ── Rules ─────────────────────────────────────────────
all: $(TARGET)

$(TARGET): $(OBJ)
	@mkdir -p $(BIN_DIR)
	$(CC) $(OBJ) $(LDFLAGS) -o $@

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET)

clean:
	rm -rf $(OBJ_DIR)

cleanall:
	rm -rf obj bin

.PHONY: all run clean cleanall
