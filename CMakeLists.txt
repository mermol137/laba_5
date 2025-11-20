cmake_minimum_required(VERSION 3.15)
project(Lab06)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Поиск Google Test
find_package(GTest REQUIRED)

# Основная программа
add_executable(lab06_main main.cpp)

# Тесты
add_executable(lab06_tests tests.cpp)
target_link_libraries(lab06_tests GTest::gtest_main)

# Включить директорию с исходниками
target_include_directories(lab06_main PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_include_directories(lab06_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})