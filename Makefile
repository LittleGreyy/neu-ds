# =============================================================================
# Makefile —— 给装了 make 的环境用（Windows 下更推荐 build.bat 或 CMake）
#   make          编译主程序和两个自检
#   make run      跑主程序
#   make test     跑两个自检
#   make clean    删掉 build 目录
# =============================================================================

CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -g -I.
BUILD    = build

CORE_CPP = common/Random.cpp common/Clock.cpp dao/DBUtil.cpp \
           service/ConfigService.cpp service/RandomInputStrategy.cpp \
           service/FileInputStrategy.cpp service/ManualInputStrategy.cpp \
           service/BankService.cpp service/SimulationRunService.cpp \
           service/StatisticsService.cpp service/HistoryService.cpp \
           service/SensitivityService.cpp

all: $(BUILD)/neu_ds.exe $(BUILD)/test_layers.exe $(BUILD)/test_sheng.exe

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/neu_ds.exe: main.cpp $(CORE_CPP) | $(BUILD)
	$(CXX) $(CXXFLAGS) main.cpp $(CORE_CPP) -o $@

$(BUILD)/test_layers.exe: tests/test_layers.cpp common/Random.cpp common/Clock.cpp service/StatisticsService.cpp | $(BUILD)
	$(CXX) $(CXXFLAGS) tests/test_layers.cpp common/Random.cpp common/Clock.cpp service/StatisticsService.cpp -o $@

$(BUILD)/test_sheng.exe: tests/test_sheng.cpp $(CORE_CPP) | $(BUILD)
	$(CXX) $(CXXFLAGS) tests/test_sheng.cpp $(CORE_CPP) -o $@

run: $(BUILD)/neu_ds.exe
	./$(BUILD)/neu_ds.exe

test: $(BUILD)/test_layers.exe $(BUILD)/test_sheng.exe
	./$(BUILD)/test_layers.exe
	./$(BUILD)/test_sheng.exe

clean:
	rm -rf $(BUILD)

.PHONY: all run test clean