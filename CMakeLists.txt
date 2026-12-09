cmake_minimum_required(VERSION 3.10)
project(bank_sim LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if (MSVC)
    add_compile_options(/utf-8 /W4)
else()
    add_compile_options(-Wall -Wextra)
endif()

# 核心库：除 main.cpp 以外的全部实现
file(GLOB CORE_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
list(REMOVE_ITEM CORE_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp")

add_library(bank_core STATIC ${CORE_SOURCES})
target_include_directories(bank_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")

# 可执行程序
add_executable(bank_sim src/main.cpp)
target_link_libraries(bank_sim PRIVATE bank_core)

# 单元测试
enable_testing()
add_executable(bank_tests tests/test_main.cpp)
target_link_libraries(bank_tests PRIVATE bank_core)
add_test(NAME unit_tests COMMAND bank_tests)

# 输出目录统一到 bin/
set_target_properties(bank_sim bank_tests PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/bin")
