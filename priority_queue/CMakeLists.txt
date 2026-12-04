cmake_minimum_required(VERSION 4.0)
project(priority_queue)

set(CMAKE_CXX_STANDARD 20)

add_executable(priority_queue main.cpp
        src/priority_queue.h)
