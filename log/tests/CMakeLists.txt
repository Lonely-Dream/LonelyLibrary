cmake_minimum_required(VERSION 3.14)

add_executable(log_tests
    test_log.c
)

target_compile_options(log_tests PRIVATE -Wall -Wextra -Werror)
target_link_libraries(log_tests PRIVATE log::log)

add_test(NAME log_tests COMMAND log_tests)
