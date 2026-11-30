cmake_minimum_required(VERSION 3.16)
project(sbp_ble_uart_tests C)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
add_executable(test_uart_frame
    test_uart_frame.c
    ../main/sbp_uart_frame.c
)
target_include_directories(test_uart_frame PRIVATE ../main)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(test_uart_frame PRIVATE -Wall -Wextra -Werror -pedantic)
endif()
enable_testing()
add_test(NAME uart_frame COMMAND test_uart_frame)
