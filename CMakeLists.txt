cmake_minimum_required(VERSION 3.20)
project(neu_ds LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# 四层 + 横切：每一层对应一个文件夹
#   entity/  dao/  service/  view/(冻结)  common/
# 模板容器与泛型 Dao 为 header-only，.cpp 为工具与各 Service 实现
add_library(bank_core STATIC
    common/Random.cpp
    common/Clock.cpp
    dao/DBUtil.cpp
    service/ConfigService.cpp
    service/RandomInputStrategy.cpp
    service/FileInputStrategy.cpp
    service/ManualInputStrategy.cpp
    service/BankService.cpp
    service/SimulationRunService.cpp
    service/StatisticsService.cpp
    service/HistoryService.cpp
    service/SensitivityService.cpp
)
target_include_directories(bank_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
# 中文注释：MSVC 需要 /utf-8
target_compile_options(bank_core PUBLIC $<$<CXX_COMPILER_ID:MSVC>:/utf-8>)

# 可选：链接本机真实 MySQL 8.0（C:/Program Files/MySQL/MySQL Server 8.0）
# 默认 OFF = 内存后端，课设演示无需启动数据库；ON = 走 libmysql 真实 CRUD
option(NEU_DS_USE_MYSQL "Use MySQL 8.0 via libmysql" OFF)
if(NEU_DS_USE_MYSQL)
    find_path(MYSQL_INCLUDE_DIR mysql.h
        PATHS "C:/Program Files/MySQL/MySQL Server 8.0/include")
    find_library(MYSQL_LIBRARY NAMES libmysql mysqlclient
        PATHS "C:/Program Files/MySQL/MySQL Server 8.0/lib")
    if(MYSQL_INCLUDE_DIR AND MYSQL_LIBRARY)
        target_include_directories(bank_core PUBLIC ${MYSQL_INCLUDE_DIR})
        target_link_libraries(bank_core PUBLIC ${MYSQL_LIBRARY})
        target_compile_definitions(bank_core PUBLIC NEU_DS_USE_MYSQL)
    else()
        message(WARNING "MySQL headers/libs not found; fallback to in-memory backend.")
    endif()
endif()

add_executable(neu_ds main.cpp)
target_link_libraries(neu_ds PRIVATE bank_core)

enable_testing()
add_executable(test_layers tests/test_layers.cpp)
target_link_libraries(test_layers PRIVATE bank_core)
add_test(NAME layers COMMAND test_layers)
