CXX          := g++
CXX_WIN      := x86_64-w64-mingw32-g++
CXX_MAC      := zig c++ -target aarch64-macos
CXXFLAGS     := -O2 -Wall -std=c++17 -Isrc
LDFLAGS_WIN  := -static

SRC_DIR      := src
BUILD_DIR    := build
OBJ_DIR      := $(BUILD_DIR)/obj

SRCS         := $(wildcard $(SRC_DIR)/*.cpp) \
                $(wildcard $(SRC_DIR)/models/*.cpp) \
                $(wildcard $(SRC_DIR)/engine/*.cpp) \
                $(wildcard $(SRC_DIR)/ui/*.cpp)
HEADERS      := $(wildcard $(SRC_DIR)/models/*.hpp) \
                $(wildcard $(SRC_DIR)/engine/*.hpp) \
                $(wildcard $(SRC_DIR)/ui/*.hpp)
OBJS         := $(SRCS:$(SRC_DIR)/%.cpp=$(OBJ_DIR)/%.o)

BIN          := $(BUILD_DIR)/simulator
BIN_LINUX    := $(BUILD_DIR)/simulator-linux
BIN_WINDOWS  := $(BUILD_DIR)/simulator-windows.exe
BIN_MACOS    := $(BUILD_DIR)/simulator-macos

.PHONY: all native linux windows macos clean

all: native

# Compilation native incrémentale (objets dans build/obj/)
native: $(BIN)

$(BIN): $(OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(OBJS) -o $@

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp $(HEADERS)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Builds de release par plateforme (compilation directe)
linux: $(SRCS) $(HEADERS)
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(SRCS) -o $(BIN_LINUX)

windows: $(SRCS) $(HEADERS)
	@mkdir -p $(BUILD_DIR)
	$(CXX_WIN) $(CXXFLAGS) $(LDFLAGS_WIN) $(SRCS) -o $(BIN_WINDOWS)

macos: $(SRCS) $(HEADERS)
	@mkdir -p $(BUILD_DIR)
	$(CXX_MAC) $(CXXFLAGS) $(SRCS) -o $(BIN_MACOS)

clean:
	rm -rf $(BUILD_DIR)
