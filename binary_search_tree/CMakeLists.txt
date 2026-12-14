cmake_minimum_required(VERSION 4.0)
project(binary_search_tree)

set(CMAKE_CXX_STANDARD 20)

add_executable(binary_search_tree main.cpp
        example/BinarySearchTree.cpp
        example/BinarySearchTree.h)
