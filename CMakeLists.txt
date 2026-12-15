cmake_minimum_required(VERSION 3.20)
project(lab5_variant19 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
option(ENABLE_ASAN "Build with AddressSanitizer" OFF)

add_library(station_tree station_tree.cpp)
target_include_directories(station_tree PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
add_executable(lab5 main.cpp)
target_link_libraries(lab5 PRIVATE station_tree)

find_package(GTest QUIET)
if(NOT GTest_FOUND)
    include(FetchContent)
    FetchContent_Declare(googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.15.2
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
endif()

enable_testing()
add_executable(lab5_tests tests.cpp)
target_link_libraries(lab5_tests PRIVATE station_tree GTest::gtest_main)

foreach(target station_tree lab5 lab5_tests)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /utf-8)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    if(ENABLE_ASAN)
        if(MSVC)
            target_compile_options(${target} PRIVATE /fsanitize=address /Zi)
            target_link_options(${target} PRIVATE /INCREMENTAL:NO /DEBUG)
        elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(${target} PRIVATE -fsanitize=address -fno-omit-frame-pointer)
            target_link_options(${target} PRIVATE -fsanitize=address)
        else()
            message(FATAL_ERROR "AddressSanitizer is not supported by this compiler")
        endif()
    endif()
endforeach()

include(GoogleTest)
gtest_discover_tests(lab5_tests)
