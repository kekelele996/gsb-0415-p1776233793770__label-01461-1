# ============================================================
# 3D Terrain Game — Makefile
# Supports: mingw64 (Windows) / clang+gcc (macOS/Linux)
# Usage:  mingw32-make          (Windows)
#         make                  (macOS / Linux)
# ============================================================

# --- Detect platform ---
ifeq ($(OS),Windows_NT)
    PLATFORM := windows
else
    UNAME := $(shell uname -s)
    ifeq ($(UNAME),Darwin)
        PLATFORM := macos
    else
        PLATFORM := linux
    endif
endif

# --- Compiler ---
CC       := gcc
CFLAGS   := -std=c11 -Wall -Wextra -Wpedantic -Werror -O2 -Iinclude
LDFLAGS  :=

ifeq ($(PLATFORM),windows)
    # MinGW64 on Windows
    LDFLAGS += -lopengl32 -lglfw3 -lglew32 -lgdi32 -luser32 -lkernel32 -lm
    TARGET  := backend.exe
else ifeq ($(PLATFORM),macos)
    CFLAGS  += $(shell pkg-config --cflags glfw3 glew)
    LDFLAGS += $(shell pkg-config --libs glfw3 glew) -framework OpenGL -lm
    TARGET  := backend
else
    # Linux
    CFLAGS  += $(shell pkg-config --cflags glfw3 glew)
    LDFLAGS += $(shell pkg-config --libs glfw3 glew) -lGL -lm
    TARGET  := backend
endif

# --- Sources ---
SRC_DIR  := src
SRCS     := $(wildcard $(SRC_DIR)/*.c)
OBJS     := $(SRCS:.c=.o)

# --- Rules ---
.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(SRC_DIR)/%.o: $(SRC_DIR)/%.c
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
ifeq ($(PLATFORM),windows)
	del /Q $(SRC_DIR)\*.o $(TARGET) 2>nul || exit 0
else
	rm -f $(SRC_DIR)/*.o $(TARGET)
endif
