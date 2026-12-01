cmake_minimum_required(VERSION 4.0)
project(Stack_queue)

set(CMAKE_CXX_STANDARD 20)

add_executable(Stack_queue main.cpp
        src/stack.h
        src/queue.h)
