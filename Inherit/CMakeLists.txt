cmake_minimum_required(VERSION 4.0)
project(inherit LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(inherit
    main.cpp
    examples/01_access_modes.cpp
    examples/02_special_members.cpp
    examples/03_scope_hiding.cpp
    examples/04_polymorphism.cpp
    examples/05_conversion_slicing.cpp
    examples/06_friend_inheritance.cpp
    examples/07_static_members.cpp
    examples/08_multiple_diamond.cpp
    examples/09_composition_vs_inheritance.cpp
        examples/01_access_modes.cpp
)

if(MSVC)
    target_compile_options(inherit PRIVATE /W4 /utf-8)
else()
    target_compile_options(inherit PRIVATE -Wall -Wextra -Wpedantic)
endif()
