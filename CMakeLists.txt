cmake_minimum_required(VERSION 3.14)
project(linux-system-monitor-cpp VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

include_directories(include)

set(SOURCES
    src/main.cpp
    src/SystemMonitor.cpp
    src/CpuMonitor.cpp
    src/MemoryMonitor.cpp
    src/ProcessMonitor.cpp
    src/Utils.cpp
)

add_executable(linux-system-monitor ${SOURCES})

find_package(Threads REQUIRED)
target_link_libraries(linux-system-monitor PRIVATE Threads::Threads)
