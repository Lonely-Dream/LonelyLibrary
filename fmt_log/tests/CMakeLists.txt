cmake_minimum_required(VERSION 3.14)

add_executable(fmt_log_tests test_fmt_log.cpp)
target_compile_options(fmt_log_tests PRIVATE -Wall -Wextra -Werror)
target_link_libraries(fmt_log_tests PRIVATE fmt_log::fmt_log)

add_test(NAME fmt_log_tests COMMAND fmt_log_tests)
