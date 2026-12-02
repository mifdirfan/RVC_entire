cmake_minimum_required(VERSION 3.20)
project(rvc_controller LANGUAGES C CXX)

# Production code: C11. Unit tests: C++17 with GoogleTest.
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(RVC_COVERAGE "Instrument production C code for statement, branch and MC/DC coverage" ON)

include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.tar.gz
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()
include(GoogleTest)

# ---------------------------------------------------------------------------
# Production library: one C source per Structure Chart module group.
# Modules are appended here as they are implemented (TDD GREEN step).
# ---------------------------------------------------------------------------
set(RVC_CORE_SOURCES
  src/sensor_store.c
  src/capture_sensor_values.c
  src/generate_tick.c
  src/command_direction.c
  src/command_cleaner_mode.c
  src/issue_actuator_commands.c
  src/controller.c
  src/rvc_main.c
)

add_library(rvc_core STATIC ${RVC_CORE_SOURCES} include/rvc_types.h)
set_target_properties(rvc_core PROPERTIES LINKER_LANGUAGE C)
target_include_directories(rvc_core PUBLIC ${CMAKE_SOURCE_DIR}/include)
target_compile_options(rvc_core PRIVATE -Wall -Wextra -Wpedantic -Werror)
if(RVC_COVERAGE)
  # -fcondition-coverage (GCC >= 14) records masking MC/DC per condition.
  target_compile_options(rvc_core PRIVATE -O0 --coverage -fcondition-coverage)
  target_link_options(rvc_core PUBLIC --coverage)
endif()

# Static runtime so test executables run without MSYS2 DLLs on PATH.
set(RVC_TEST_LINK_OPTIONS -static)

# rvc_add_unit_test(<name> <test.cpp> [extra sources...])
function(rvc_add_unit_test name)
  add_executable(${name} ${ARGN})
  target_link_libraries(${name} PRIVATE rvc_core GTest::gtest_main)
  target_link_options(${name} PRIVATE ${RVC_TEST_LINK_OPTIONS})
  gtest_discover_tests(${name} DISCOVERY_TIMEOUT 60)
endfunction()

# ---------------------------------------------------------------------------
# Unit tests are appended below as each module is developed (TDD RED step).
# ---------------------------------------------------------------------------
rvc_add_unit_test(sensor_store_test tests/sensor_store_test.cpp)
rvc_add_unit_test(capture_sensor_values_test tests/capture_sensor_values_test.cpp)
rvc_add_unit_test(generate_tick_test tests/generate_tick_test.cpp)
rvc_add_unit_test(command_direction_test tests/command_direction_test.cpp)
rvc_add_unit_test(command_cleaner_mode_test tests/command_cleaner_mode_test.cpp)
rvc_add_unit_test(issue_actuator_commands_test tests/issue_actuator_commands_test.cpp)
rvc_add_unit_test(issue_actuator_commands_order_test tests/issue_actuator_commands_order_test.cpp)
rvc_add_unit_test(controller_test tests/controller_test.cpp)
rvc_add_unit_test(rvc_main_test tests/rvc_main_test.cpp)

# ---------------------------------------------------------------------------
# RVC controller program (C main) and its end-to-end CLI check.
# ---------------------------------------------------------------------------
add_executable(rvc src/main.c)
target_link_libraries(rvc PRIVATE rvc_core)
target_compile_options(rvc PRIVATE -Wall -Wextra -Wpedantic -Werror)
target_link_options(rvc PRIVATE ${RVC_TEST_LINK_OPTIONS})

add_test(NAME RvcCli.BackwardDustScenario
  COMMAND ${CMAKE_COMMAND}
    -DEXE=$<TARGET_FILE:rvc>
    -DINPUT=${CMAKE_SOURCE_DIR}/tests/cli/backward_dust_scenario.txt
    -DEXPECTED=${CMAKE_SOURCE_DIR}/tests/cli/backward_dust_expected.txt
    -P ${CMAKE_SOURCE_DIR}/tests/cli/run_cli_test.cmake)
