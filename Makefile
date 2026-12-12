# MiniGit Build Configuration (w64devkit GCC 15.2.0 + Raylib)
# Compiles directly from .cpp source files (no intermediate .o files).

W64_BIN    := C:/raylib/w64devkit/bin
export PATH := C:\raylib\w64devkit\bin;$(PATH)
CXX        := $(W64_BIN)/g++.exe -B $(W64_BIN)/
RAYLIB_DIR := C:/raylib/raylib/src

CXXFLAGS   := -std=c++17 -Wall -Wextra -O2 -Iinclude
GUI_CFLAGS := $(CXXFLAGS) -I$(RAYLIB_DIR)
GUI_LIBS   := -L$(RAYLIB_DIR) -lraylib -lopengl32 -lgdi32 -lwinmm

CORE_SRCS  := $(wildcard src/core/*.cpp)
CLI_SRCS   := $(wildcard src/cli/*.cpp)
GUI_SRCS   := $(wildcard src/gui/*.cpp)

CLI_TARGET := minigit.exe
GUI_TARGET := minigit_gui.exe

.PHONY: all cli gui clean

all: cli gui

cli: $(CLI_TARGET)

gui: $(GUI_TARGET)

$(CLI_TARGET): $(CORE_SRCS) $(CLI_SRCS)
	$(CXX) $(CXXFLAGS) -o $@ $(CORE_SRCS) $(CLI_SRCS)

$(GUI_TARGET): $(CORE_SRCS) $(GUI_SRCS)
	$(CXX) $(GUI_CFLAGS) -o $@ $(CORE_SRCS) $(GUI_SRCS) $(GUI_LIBS)

clean:
	@powershell -NoProfile -Command "Remove-Item -Force -ErrorAction SilentlyContinue '$(CLI_TARGET)', '$(GUI_TARGET)'"
