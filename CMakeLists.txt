cmake_minimum_required(VERSION 3.20)
project(numpuzzle LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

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
    -Wall -Wextra -Wpedantic -Wconversion
)

add_executable(numpuzzle src/main.cpp)
target_link_libraries(numpuzzle PRIVATE puzzle_core)
target_compile_options(numpuzzle PRIVATE -Wall -Wextra -Wpedantic -Wconversion)

include(FetchContent)
include(CTest)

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
    target_compile_options(unit_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
    gtest_discover_tests(unit_tests)
endif()
