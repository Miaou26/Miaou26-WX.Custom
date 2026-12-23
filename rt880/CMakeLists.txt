cmake_minimum_required(VERSION 3.16)

project(wavex_rt880_host VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_library(wavex_rt880_core
    src/app.c
    src/menu.c
    src/vfo.c
    src/channels.c
    src/radio.c
    src/config.c
    src/diagnostics.c
)
target_include_directories(wavex_rt880_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(wavex_rt880_core PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

add_executable(wavex_rt880_host src/main_host.c)
target_link_libraries(wavex_rt880_host PRIVATE wavex_rt880_core)

enable_testing()
add_executable(wavex_rt880_tests tests/test_app.c)
target_link_libraries(wavex_rt880_tests PRIVATE wavex_rt880_core)
add_test(NAME wavex_rt880_state_tests COMMAND wavex_rt880_tests)

add_executable(wavex_rt880_menu_tests tests/test_menu.c)
target_link_libraries(wavex_rt880_menu_tests PRIVATE wavex_rt880_core)
add_test(NAME wavex_rt880_menu_tests COMMAND wavex_rt880_menu_tests)

add_executable(wavex_rt880_vfo_tests tests/test_vfo.c)
target_link_libraries(wavex_rt880_vfo_tests PRIVATE wavex_rt880_core)
add_test(NAME wavex_rt880_vfo_tests COMMAND wavex_rt880_vfo_tests)

add_executable(wavex_rt880_channel_tests tests/test_channels.c)
target_link_libraries(wavex_rt880_channel_tests PRIVATE wavex_rt880_core)
add_test(NAME wavex_rt880_channel_tests COMMAND wavex_rt880_channel_tests)

add_executable(wavex_rt880_radio_tests tests/test_radio.c)
target_link_libraries(wavex_rt880_radio_tests PRIVATE wavex_rt880_core)
add_test(NAME wavex_rt880_radio_tests COMMAND wavex_rt880_radio_tests)

add_executable(wavex_rt880_config_tests tests/test_config.c)
target_link_libraries(wavex_rt880_config_tests PRIVATE wavex_rt880_core)
add_test(NAME wavex_rt880_config_tests COMMAND wavex_rt880_config_tests)

add_executable(wavex_rt880_diagnostics_tests tests/test_diagnostics.c)
target_link_libraries(wavex_rt880_diagnostics_tests PRIVATE wavex_rt880_core)
add_test(NAME wavex_rt880_diagnostics_tests COMMAND wavex_rt880_diagnostics_tests)
