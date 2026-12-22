# Le principal du code a été fait par Ethan Le Neindre, cependant j'ai utilisé Gemini pour intégrer Google test et réorganiser les imports avec la structure que nous avons choisi
CXX          := g++
CXX_WIN      := x86_64-w64-mingw32-g++
CXX_MAC      := zig c++ -target aarch64-macos

UNAME_S := $(shell uname -s)

SFML_MAC_PREFIX ?= /opt/homebrew
SFML_MAC_INCS   := -I$(SFML_MAC_PREFIX)/include
SFML_MAC_LIBS   := -L$(SFML_MAC_PREFIX)/lib -lsfml-graphics -lsfml-audio -lsfml-window -lsfml-system

SFML_WIN_PREFIX ?= /usr/x86_64-w64-mingw32
SFML_WIN_INCS   := -I$(SFML_WIN_PREFIX)/include
SFML_WIN_LIBS   := -L$(SFML_WIN_PREFIX)/lib -lsfml-graphics -lsfml-audio -lsfml-window -lsfml-system

SFML_LINUX_INCS := $(shell pkg-config --cflags sfml-graphics sfml-window sfml-system 2>/dev/null)
SFML_LINUX_LIBS := $(shell pkg-config --libs sfml-graphics sfml-window sfml-system 2>/dev/null)
ifeq ($(strip $(SFML_LINUX_LIBS)),)
SFML_LINUX_LIBS := -lsfml-graphics -lsfml-window -lsfml-system
endif

ifeq ($(UNAME_S),Darwin)
SFML_NATIVE_INCS := $(SFML_MAC_INCS)
SFML_NATIVE_LIBS := $(SFML_MAC_LIBS)
else
SFML_NATIVE_INCS := $(SFML_LINUX_INCS)
SFML_NATIVE_LIBS := $(SFML_LINUX_LIBS)
endif

CXXFLAGS     := -O2 -Wall -std=c++17 -Isrc
LDFLAGS_WIN  := -static

SRC_DIR      := src
TEST_DIR     := tests
THIRD_PARTY  := third_party
GTEST_DIR    := $(THIRD_PARTY)/googletest/googletest
BUILD_DIR    := build
OBJ_DIR      := $(BUILD_DIR)/obj

SRCS         := $(shell find $(SRC_DIR) -name '*.cpp')
HEADERS      := $(shell find $(SRC_DIR) -name '*.hpp')
OBJS         := $(SRCS:$(SRC_DIR)/%.cpp=$(OBJ_DIR)/%.o)

APP_SRCS     := $(filter-out $(SRC_DIR)/main.cpp, $(SRCS))
APP_OBJS     := $(filter-out $(OBJ_DIR)/main.o, $(OBJS))

NATIVE_OBJ_DIR := $(OBJ_DIR)/native
NATIVE_OBJS    := $(SRCS:$(SRC_DIR)/%.cpp=$(NATIVE_OBJ_DIR)/%.o)

TEST_SRCS    := $(wildcard $(TEST_DIR)/*.cpp)
TEST_OBJS    := $(TEST_SRCS:$(TEST_DIR)/%.cpp=$(OBJ_DIR)/tests/%.o)

GTEST_INCS   := -I$(GTEST_DIR)/include -I$(GTEST_DIR)
GTEST_SRCS   := $(GTEST_DIR)/src/gtest-all.cc $(GTEST_DIR)/src/gtest_main.cc
GTEST_OBJS   := $(OBJ_DIR)/gtest/gtest-all.o $(OBJ_DIR)/gtest/gtest_main.o

BIN          := $(BUILD_DIR)/simulator
BIN_LINUX    := $(BUILD_DIR)/simulator-linux
BIN_WINDOWS  := $(BUILD_DIR)/simulator-windows.exe
BIN_MACOS    := $(BUILD_DIR)/simulator-macos

TEST_BIN         := $(BUILD_DIR)/tests
TEST_BIN_LINUX   := $(BUILD_DIR)/tests-linux
TEST_BIN_WINDOWS := $(BUILD_DIR)/tests-windows.exe
TEST_BIN_MACOS   := $(BUILD_DIR)/tests-macos

.PHONY: all native linux windows macos test test-linux test-windows test-macos clean distclean

all: native

native: $(BIN)

$(BIN): $(NATIVE_OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(SFML_NATIVE_INCS) -DUSE_SFML $(NATIVE_OBJS) $(SFML_NATIVE_LIBS) -o $@

$(NATIVE_OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp $(HEADERS)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(SFML_NATIVE_INCS) -DUSE_SFML -c $< -o $@

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp $(HEADERS)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

linux: $(SRCS) $(HEADERS)
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(SRCS) -o $(BIN_LINUX)

windows: $(SRCS) $(HEADERS)
	@mkdir -p $(BUILD_DIR)
	$(CXX_WIN) $(CXXFLAGS) $(LDFLAGS_WIN) $(SRCS) -o $(BIN_WINDOWS)

macos: $(SRCS) $(HEADERS)
	@mkdir -p $(BUILD_DIR)
	$(CXX_MAC) $(CXXFLAGS) $(SFML_MAC_INCS) -DUSE_SFML $(SRCS) $(SFML_MAC_LIBS) -o $(BIN_MACOS)

$(GTEST_DIR)/src/gtest-all.cc:
	@mkdir -p $(THIRD_PARTY)
	git -c advice.detachedHead=false clone --depth 1 --branch v1.15.2 https://github.com/google/googletest.git $(THIRD_PARTY)/googletest

$(GTEST_DIR)/src/gtest_main.cc: $(GTEST_DIR)/src/gtest-all.cc

$(OBJ_DIR)/gtest/%.o: $(GTEST_DIR)/src/%.cc
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(GTEST_INCS) -pthread -c $< -o $@

$(OBJ_DIR)/tests/%.o: $(TEST_DIR)/%.cpp $(HEADERS) | $(GTEST_DIR)/src/gtest-all.cc
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(GTEST_INCS) -pthread -c $< -o $@

$(TEST_BIN): $(GTEST_OBJS) $(APP_OBJS) $(TEST_OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -pthread $^ -o $@

test: $(TEST_BIN)
	./$(TEST_BIN)

test-linux: $(APP_SRCS) $(TEST_SRCS) $(HEADERS) | $(GTEST_DIR)/src/gtest-all.cc
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(GTEST_INCS) -pthread $(APP_SRCS) $(TEST_SRCS) $(GTEST_SRCS) -o $(TEST_BIN_LINUX)

test-windows: $(APP_SRCS) $(TEST_SRCS) $(HEADERS) | $(GTEST_DIR)/src/gtest-all.cc
	@mkdir -p $(BUILD_DIR)
	$(CXX_WIN) $(CXXFLAGS) $(LDFLAGS_WIN) $(GTEST_INCS) $(APP_SRCS) $(TEST_SRCS) $(GTEST_SRCS) -o $(TEST_BIN_WINDOWS)

test-macos: $(APP_SRCS) $(TEST_SRCS) $(HEADERS) | $(GTEST_DIR)/src/gtest-all.cc
	@mkdir -p $(BUILD_DIR)
	$(CXX_MAC) $(CXXFLAGS) $(GTEST_INCS) $(APP_SRCS) $(TEST_SRCS) $(GTEST_SRCS) -o $(TEST_BIN_MACOS)

clean:
	rm -rf $(BUILD_DIR)

distclean: clean
	rm -rf $(THIRD_PARTY)