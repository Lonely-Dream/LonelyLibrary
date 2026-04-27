cmake_minimum_required(VERSION 3.14)

file(GLOB EXAMPLE_SOURCES *.c)

foreach(EXAMPLE_SRC ${EXAMPLE_SOURCES})
    get_filename_component(EXAMPLE_NAME ${EXAMPLE_SRC} NAME_WE)
    add_executable(${EXAMPLE_NAME}.elf ${EXAMPLE_SRC})
    target_compile_options(${EXAMPLE_NAME}.elf PRIVATE -Wall -Wextra -Werror)
    target_link_libraries(${EXAMPLE_NAME}.elf PRIVATE circular_queue::circular_queue)
endforeach()
