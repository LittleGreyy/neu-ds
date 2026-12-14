@echo off
rem ============================================================================
rem build.bat —— 一键编译（不用 CMake，直接调 g++）
rem   用法：双击，或在命令行里执行 build.bat
rem   要求：g++ 在 PATH 里（MinGW-w64）
rem   产物：build\neu_ds.exe、build\test_layers.exe、build\test_sheng.exe
rem ============================================================================
chcp 65001 >nul
setlocal

if not exist build mkdir build

set CXX=g++
set FLAGS=-std=c++17 -Wall -Wextra -g -I.

echo [1/3] 编译主程序 ...
%CXX% %FLAGS% main.cpp ^
    common\Random.cpp common\Clock.cpp ^
    dao\DBUtil.cpp ^
    service\ConfigService.cpp service\RandomInputStrategy.cpp ^
    service\FileInputStrategy.cpp service\ManualInputStrategy.cpp ^
    service\BankService.cpp service\SimulationRunService.cpp ^
    service\StatisticsService.cpp service\HistoryService.cpp ^
    service\SensitivityService.cpp ^
    -o build\neu_ds.exe
if errorlevel 1 goto fail

echo [2/3] 编译 test_layers ...
%CXX% %FLAGS% tests\test_layers.cpp ^
    common\Random.cpp common\Clock.cpp ^
    service\StatisticsService.cpp ^
    -o build\test_layers.exe
if errorlevel 1 goto fail

echo [3/3] 编译 test_sheng ...
%CXX% %FLAGS% tests\test_sheng.cpp ^
    common\Random.cpp common\Clock.cpp dao\DBUtil.cpp ^
    service\ConfigService.cpp service\RandomInputStrategy.cpp ^
    service\FileInputStrategy.cpp service\ManualInputStrategy.cpp ^
    service\BankService.cpp service\StatisticsService.cpp ^
    service\HistoryService.cpp service\SensitivityService.cpp ^
    service\SimulationRunService.cpp ^
    -o build\test_sheng.exe
if errorlevel 1 goto fail

echo.
echo 编译成功，可以运行：
echo    build\neu_ds.exe
echo    build\test_layers.exe
echo    build\test_sheng.exe
goto end

:fail
echo.
echo 编译失败，请把上面的报错发出来。

:end
endlocal