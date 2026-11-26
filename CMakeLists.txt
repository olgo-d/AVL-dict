cmake_minimum_required(VERSION 3.10)

project(AVL-dict LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(dictionary
    dictionary.cpp
    dictionary.hpp
)

target_include_directories(dictionary PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

add_executable(AVL-dict main.cpp)
target_link_libraries(AVL-dict PRIVATE dictionary)

enable_testing()
find_package(GTest REQUIRED)
include(GoogleTest)

add_executable(functional_tests
    tests/functional_tests.cpp
)

target_link_libraries(functional_tests PRIVATE
    dictionary
    GTest::gtest_main
)

gtest_discover_tests(functional_tests)

add_executable(stress_tests
    tests/stress_tests.cpp
)

target_link_libraries(stress_tests PRIVATE
    dictionary
    GTest::gtest_main
)

gtest_discover_tests(stress_tests)
