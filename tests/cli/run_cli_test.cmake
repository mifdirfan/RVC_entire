# Runs the rvc executable on an input file and compares stdout with the
# expected file (line endings normalised).
# Usage: cmake -DEXE=<rvc> -DINPUT=<in.txt> -DEXPECTED=<expected.txt> -P run_cli_test.cmake
execute_process(
  COMMAND "${EXE}"
  INPUT_FILE "${INPUT}"
  OUTPUT_VARIABLE actual
  RESULT_VARIABLE status)
if(NOT status EQUAL 0)
  message(FATAL_ERROR "rvc exited with status ${status}\n${actual}")
endif()
file(READ "${EXPECTED}" expected)
string(REPLACE "\r\n" "\n" actual "${actual}")
string(REPLACE "\r\n" "\n" expected "${expected}")
if(NOT actual STREQUAL expected)
  message(FATAL_ERROR "Output mismatch.\n--- expected ---\n${expected}\n--- actual ---\n${actual}")
endif()
