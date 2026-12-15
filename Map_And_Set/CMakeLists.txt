cmake_minimum_required(VERSION 4.0)
project(Map_And_Set)

set(CMAKE_CXX_STANDARD 20)

add_executable(Map_And_Set main.cpp)

include(CTest)
foreach(demo IN ITEMS set_operations frequency ranking bounds courses rename_key)
    add_executable(${demo} example/${demo}.cpp)
    if(BUILD_TESTING)
        add_test(NAME ${demo} COMMAND ${demo})
    endif()
endforeach()
