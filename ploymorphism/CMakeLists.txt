cmake_minimum_required(VERSION 4.0)
project(ploymorphism LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(ploymorphism
    main.cpp
    examples/01_static_polymorphism.cpp
    examples/02_dynamic_polymorphism.cpp
    examples/03_object_slicing.cpp
    examples/04_override_details.cpp
)

if(MSVC)
    target_compile_options(ploymorphism PRIVATE /W4 /utf-8)
else()
    target_compile_options(ploymorphism PRIVATE -Wall -Wextra -Wpedantic)
endif()
