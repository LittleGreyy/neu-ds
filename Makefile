# bank-sim Makefile —— 仅依赖 g++，无需 cmake
CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Iinclude
LDFLAGS  ?=

ifeq ($(OS),Windows_NT)
EXE := .exe
endif

CORE_SRC := $(filter-out src/main.cpp,$(wildcard src/*.cpp))
HEADERS  := $(wildcard include/bank/*.h)
TARGET    = bank_sim$(EXE)
TEST_BIN  = bank_tests$(EXE)

.PHONY: all run test clean demo

all: $(TARGET) $(TEST_BIN)

$(TARGET): $(CORE_SRC) src/main.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) -o $@ $(CORE_SRC) src/main.cpp $(LDFLAGS)

$(TEST_BIN): $(CORE_SRC) tests/test_main.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) -o $@ $(CORE_SRC) tests/test_main.cpp $(LDFLAGS)

test: $(TEST_BIN)
	./$(TEST_BIN)

run: $(TARGET)
	./$(TARGET)

# 一键演示：跑随机场景并把报表导出到 out/
demo: $(TARGET)
	./$(TARGET) --random --out out

clean:
	rm -f $(TARGET) $(TEST_BIN) *.o
