cmake_minimum_required(VERSION 3.20)
project(numpuzzle LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# без оптимізацій перебір у рази повільніший
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

# MSVC не розуміє прапорці GCC/Clang
if(MSVC)
    set(PUZZLE_WARNINGS /W4 /utf-8)
else()
    set(PUZZLE_WARNINGS -Wall -Wextra -Wpedantic -Wconversion)
endif()

add_library(puzzle_core
    src/parser.cpp
    src/graph.cpp
    src/graph_decompose.cpp
    src/solver.cpp
)

target_include_directories(puzzle_core
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_options(puzzle_core
    PRIVATE
    ${PUZZLE_WARNINGS}
)

add_executable(numpuzzle src/main.cpp)
target_link_libraries(numpuzzle PRIVATE puzzle_core)
target_compile_options(numpuzzle PRIVATE ${PUZZLE_WARNINGS})

include(FetchContent)
include(CTest)

# прибирає попередження CMake про час файлів у завантаженому архіві
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

if(BUILD_TESTING)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)

    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
    )
    FetchContent_MakeAvailable(googletest)

    include(GoogleTest)

    add_executable(unit_tests
        tests/parserTests.cpp
        tests/graphTests.cpp
        tests/graph_decomposeTests.cpp
        tests/solverTests.cpp
    )
    target_link_libraries(unit_tests PRIVATE puzzle_core GTest::gtest_main)
    target_compile_options(unit_tests PRIVATE ${PUZZLE_WARNINGS})
    gtest_discover_tests(unit_tests)
endif()
