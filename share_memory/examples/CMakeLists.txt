cmake_minimum_required(VERSION 3.14)

# 配置日志库
# local_lib
# share_memory/examples/CMakeLists.txt
# list(APPEND CMAKE_PREFIX_PATH "../../local_lib")
# find_package(log 1.0 REQUIRED)


file(GLOB EXAMPLE_SOURCES
    *.c
    *.cpp
)

foreach(EXAMPLE_SRC ${EXAMPLE_SOURCES})
    get_filename_component(EXAMPLE_NAME ${EXAMPLE_SRC} NAME_WE)

    add_executable(${EXAMPLE_NAME}.elf ${EXAMPLE_SRC})
    target_compile_options(${EXAMPLE_NAME}.elf PRIVATE -Wall -Wextra -Werror)

    target_link_libraries(${EXAMPLE_NAME}.elf PRIVATE share_memory::share_memory)
    target_link_libraries(${EXAMPLE_NAME}.elf PRIVATE log::log)
endforeach()