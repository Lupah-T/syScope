cmake_minimum_required(VERSION 3.16)
project(SysScope VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -Wpedantic")

add_library(sysscope
    src/core/calculations.cpp
    src/core/config.cpp
    src/core/aggregator.cpp
    src/monitors/cpu_monitor.cpp
    src/monitors/memory_monitor.cpp
    src/monitors/process_monitor.cpp
    src/monitors/disk_monitor.cpp
    src/monitors/network_monitor.cpp
    src/monitors/system_info.cpp
    src/ui/dashboard.cpp
)
target_include_directories(sysscope PUBLIC include)

find_package(Curses REQUIRED)
target_include_directories(sysscope PRIVATE ${CURSES_INCLUDE_DIR})
target_link_libraries(sysscope PRIVATE ${CURSES_LIBRARIES})

add_executable(sysscope_app src/main.cpp)
target_link_libraries(sysscope_app PRIVATE sysscope)
set_target_properties(sysscope_app PROPERTIES OUTPUT_NAME sysscope)

include(CTest)
if(BUILD_TESTING)
    add_executable(sysscope_tests tests/tests.cpp)
    target_include_directories(sysscope_tests PRIVATE include)
    target_link_libraries(sysscope_tests PRIVATE sysscope)
    add_test(NAME sysscope_tests COMMAND sysscope_tests)
endif()
