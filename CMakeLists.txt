cmake_minimum_required(VERSION 3.10)
project(neu_ds_freshman LANGUAGES CXX)

# 大一版：只用到 C++98 的写法 + std::optional（C++17）。
# 用 C++17 编译是为了让 std::optional 可用；代码里没有别的 C++11 之后的特性。
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 可执行文件统一输出到 build/bin
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# 四层 + 横切
#   entity/  dao/  service/  common/
# 模板类（LinkedQueue / SortedList / BaseDaoImpl）是 header-only，
# 这里只列需要单独编译的 .cpp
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

# 让 #include "entity/Customer.h" 这种写法从项目根目录开始找
target_include_directories(bank_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# 中文注释：MSVC 需要 /utf-8，MinGW 不用
if(MSVC)
    target_compile_options(bank_core PUBLIC /utf-8)
endif()

# -----------------------------------------------------------------------------
# 可选：链接真实 MySQL 8.0
#   默认 OFF = 内存后端，课设演示不用装数据库
#   ON        = 加 -DNEU_DS_USE_MYSQL，走 libmysql 真读写
# -----------------------------------------------------------------------------
option(NEU_DS_USE_MYSQL "使用 MySQL 8.0（libmysql）" OFF)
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
        message(WARNING "找不到 MySQL 头文件/库，退回内存后端")
    endif()
endif()

add_executable(neu_ds main.cpp)
target_link_libraries(neu_ds PRIVATE bank_core)

enable_testing()

add_executable(test_layers tests/test_layers.cpp)
target_link_libraries(test_layers PRIVATE bank_core)
add_test(NAME layers COMMAND test_layers)

add_executable(test_sheng tests/test_sheng.cpp)
target_link_libraries(test_sheng PRIVATE bank_core)
add_test(NAME sheng COMMAND test_sheng)