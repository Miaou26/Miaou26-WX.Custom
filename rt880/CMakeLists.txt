cmake_minimum_required(VERSION 3.16)
project(wavex_rt880_host VERSION 0.1.0 LANGUAGES C)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
add_library(wavex_rt880_core
    src/app.c src/menu.c src/vfo.c src/channels.c src/radio.c
    src/config.c src/diagnostics.c src/hal.c src/hal_host.c src/storage.c)
target_include_directories(wavex_rt880_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(wavex_rt880_core PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_executable(wavex_rt880_host src/main_host.c)
target_link_libraries(wavex_rt880_host PRIVATE wavex_rt880_core)
enable_testing()
foreach(test_name IN ITEMS app menu vfo channels radio config diagnostics hal storage)
    add_executable(wavex_rt880_${test_name}_tests tests/test_${test_name}.c)
    target_link_libraries(wavex_rt880_${test_name}_tests PRIVATE wavex_rt880_core)
    add_test(NAME wavex_rt880_${test_name}_tests COMMAND wavex_rt880_${test_name}_tests)
endforeach()

# Compile config.c separately with test-only filesystem fault injection.
# The production core above remains linked to the unmodified libc operations.
add_executable(wavex_rt880_config_fault_tests
    tests/test_config_faults.c
    src/config.c src/channels.c src/hal.c src/storage.c)
target_include_directories(wavex_rt880_config_fault_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_definitions(wavex_rt880_config_fault_tests PRIVATE
    WAVEX_CONFIG_TESTING)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(wavex_rt880_config_fault_tests PRIVATE
        -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME wavex_rt880_config_fault_tests
    COMMAND wavex_rt880_config_fault_tests)
