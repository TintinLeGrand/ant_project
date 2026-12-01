CXX          := g++
CXX_WIN      := x86_64-w64-mingw32-g++
CXX_MAC      := zig c++ -target aarch64-macos
CXXFLAGS     := -O2 -Wall -Isrc/models
LDFLAGS_WIN  := -static

SRCS         := main.cpp $(wildcard src/controllers/*.cpp)
HEADERS      := $(wildcard src/models/*.h)

BIN          := simulator
BIN_LINUX    := simulator-linux
BIN_WINDOWS  := simulator-windows.exe
BIN_MACOS    := simulator-macos

.PHONY: all native linux windows macos clean

all: native

native: $(SRCS) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(SRCS) -o $(BIN)

linux: $(SRCS) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(SRCS) -o $(BIN_LINUX)

windows: $(SRCS) $(HEADERS)
	$(CXX_WIN) $(CXXFLAGS) $(LDFLAGS_WIN) $(SRCS) -o $(BIN_WINDOWS)

macos: $(SRCS) $(HEADERS)
	$(CXX_MAC) $(CXXFLAGS) $(SRCS) -o $(BIN_MACOS)

clean:
	rm -f $(BIN) $(BIN_LINUX) $(BIN_WINDOWS) $(BIN_MACOS)
