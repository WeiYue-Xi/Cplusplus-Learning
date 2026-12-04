cmake_minimum_required(VERSION 3.20)

project(priority_queue LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(priority_queue main.cpp)

target_include_directories(priority_queue PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

if (MSVC)
    target_compile_options(priority_queue PRIVATE /W4 /permissive-)
else()
    target_compile_options(priority_queue PRIVATE -Wall -Wextra -Wpedantic)
endif()
