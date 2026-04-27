cmake_minimum_required(VERSION 3.14)
project(LonelyLibrary VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(LL_BUILD_LOG            "Build the log subproject"            ON)
option(LL_BUILD_CIRCULAR_QUEUE "Build the circular_queue subproject" ON)
option(BUILD_EXAMPLES          "Build subproject examples"           ON)
option(BUILD_TESTS             "Build subproject tests"              OFF)

if(BUILD_TESTS)
    enable_testing()
endif()

if(LL_BUILD_LOG)
    add_subdirectory(log)
endif()

if(LL_BUILD_CIRCULAR_QUEUE)
    add_subdirectory(circular_queue)
endif()
