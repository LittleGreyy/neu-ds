cmake_minimum_required(VERSION 3.20)
project(neu_ds LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

add_library(bank_core STATIC
    src/bank/ordered_list.cpp
    src/bank/queue.cpp
    src/bank/input.cpp
    src/sim/simulator.cpp
    src/ui/stats.cpp
    src/ui/menu.cpp
)
target_include_directories(bank_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_executable(a3_bank src/main.cpp)
target_link_libraries(a3_bank PRIVATE bank_core)

enable_testing()
add_executable(test_a3 tests/test_a3.cpp)
target_link_libraries(test_a3 PRIVATE bank_core)
add_test(NAME a3_basic COMMAND test_a3)
