cmake_minimum_required(VERSION 3.16)

project(OOP_CPP LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

enable_testing()
add_subdirectory(googletest)
include(GoogleTest)

# ---- task-1: BitArray ----
add_executable(tests
        tests.cpp
        BitArray.cpp
)
target_link_libraries(tests PRIVATE GTest::gtest_main)
gtest_discover_tests(tests)

if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_compile_options(tests PRIVATE --coverage)
    target_link_options(tests PRIVATE --coverage)
endif()

# ---- task-2: word_count ----
add_library(word_count_lib STATIC
        FileReader.cpp LineParser.cpp WordStatistics.cpp
        CsvWriter.cpp WordCountController.cpp)
target_include_directories(word_count_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(word_count main.cpp)
target_link_libraries(word_count PRIVATE word_count_lib)

add_executable(run_tests tests/tests.cpp)
target_link_libraries(run_tests PRIVATE word_count_lib gtest_main)
gtest_discover_tests(run_tests)
