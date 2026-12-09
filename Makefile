# 不依赖 CMake 时的简易构建（g++ / MinGW）
CXX      ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -I.
SRC      := $(wildcard common/*.cpp dao/*.cpp service/*.cpp)
OBJ      := $(SRC:.cpp=.o)

.PHONY: all run test clean
all: neu_ds

neu_ds: $(OBJ) main.cpp
	$(CXX) $(CXXFLAGS) $(OBJ) main.cpp -o neu_ds

test: $(OBJ) tests/test_layers.cpp
	$(CXX) $(CXXFLAGS) $(OBJ) tests/test_layers.cpp -o test_layers
	./test_layers

run: all
	./neu_ds

clean:
	rm -f $(OBJ) neu_ds test_layers
