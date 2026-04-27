cmake_minimum_required(VERSION 3.14)

add_executable(circular_queue_tests test_circular_queue.c)
target_compile_options(circular_queue_tests PRIVATE -Wall -Wextra -Werror)
target_link_libraries(circular_queue_tests PRIVATE circular_queue::circular_queue)

add_test(NAME circular_queue_tests COMMAND circular_queue_tests)
