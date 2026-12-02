
cmake_minimum_required(VERSION 3.14)

project(GameOfLife LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Основная библиотека
add_library(life_core STATIC
        Rule.cpp
        Field.cpp
        Universe.cpp
        LifeFormat.cpp
        Renderer.cpp
        Command.cpp
        Game.cpp
        Options.cpp
        Presets.cpp
)

target_include_directories(life_core PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

# Предупреждения компилятора
if(MSVC)
   target_compile_options(life_core PRIVATE /W4)
else()
   target_compile_options(life_core PRIVATE
           -Wall
           -Wextra
           -Wpedantic
   )
endif()

# Основная программа
add_executable(life
        main.cpp
)

target_link_libraries(life PRIVATE life_core)

# Google Test
find_package(GTest REQUIRED)

# Тесты
enable_testing()

add_executable(life_tests
        Tests.cpp
)

target_link_libraries(life_tests PRIVATE
        life_core
        GTest::gtest
        GTest::gtest_main
)

add_test(
        NAME life_tests
        COMMAND life_tests
)

message(STATUS "Google Test found: tests will be built")
