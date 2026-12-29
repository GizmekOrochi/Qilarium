# Check the runner with deliberately wrong expectations, without modifying
# any of the reference files in the source tree.
cmake_minimum_required(VERSION 3.20)
file(MAKE_DIRECTORY "${WORK}")
set(base "${WORK}/contract")
file(REMOVE "${base}.stdout" "${base}.stderr" "${base}.stdin")

function(verify suite expected_error)
  execute_process(
    COMMAND "${CMAKE_COMMAND}" "-DEXE=${EXE}" "-DCASE=${base}.qlm" "-DEMPTY=${EMPTY}"
      "-DSUITE=${suite}" -DLIMIT=5 -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/RunCase.cmake"
    RESULT_VARIABLE status ERROR_VARIABLE log TIMEOUT 10)
  if(expected_error STREQUAL "")
    if(NOT status STREQUAL "0")
      message(FATAL_ERROR "Valid fixture rejected: ${log}")
    endif()
  else()
    string(FIND "${log}" "${expected_error}" found)
    if(status STREQUAL "0" OR found EQUAL -1)
      message(FATAL_ERROR "Expected runner failure '${expected_error}', got ${status}: ${log}")
    endif()
  endif()
endfunction()

file(WRITE "${base}.qlm" "print(42);\n")
verify(run-pass "stdout mismatch")
file(WRITE "${base}.stdout" "42\r\n")
verify(run-pass "")
file(WRITE "${base}.stdout" "42")
verify(run-pass "stdout mismatch")
file(REMOVE "${base}.stdout")
file(WRITE "${base}.qlm" "missing;\n")
verify(run-pass "Exit mismatch")
verify(run-fail "Missing expected diagnostic")
file(WRITE "${base}.stderr" "Qilarium: contract.qlm:1: Division by zero\n")
verify(run-fail "stderr mismatch")
file(WRITE "${base}.stderr" "Qilarium: contract.qlm:1: Unknown name missing\n")
verify(run-fail "")
