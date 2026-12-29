# Run one program in a fresh process. Only line endings and the source path
# are normalized. Missing sidecars require a completely silent stream.
cmake_minimum_required(VERSION 3.20)
get_filename_component(dir "${CASE}" DIRECTORY)
get_filename_component(file "${CASE}" NAME)
get_filename_component(stem "${CASE}" NAME_WLE)
set(base "${dir}/${stem}")
set(mode run)
if(stem MATCHES "\\.(ast|check|tokens|trace)$")
  set(mode "${CMAKE_MATCH_1}")
endif()

set(expected_exit 0)
if(SUITE MATCHES "^(run-fail|ui)$")
  set(expected_exit 1)
  if(mode STREQUAL "check" AND stem MATCHES "\\.deferred\\.check$")
    set(expected_exit 3)
  endif()
endif()

foreach(stream IN ITEMS stdout stderr)
  set(expected_${stream} "")
  if(EXISTS "${base}.${stream}")
    file(READ "${base}.${stream}" contents)
    string(REPLACE "\r\n" "\n" expected_${stream} "${contents}")
  endif()
endforeach()
if(NOT expected_exit EQUAL 0 AND NOT expected_stderr MATCHES "[^ \t\r\n]")
  message(FATAL_ERROR "Missing expected diagnostic in ${stem}.stderr")
endif()

set(input "${EMPTY}")
if(EXISTS "${base}.stdin")
  set(input "${base}.stdin")
endif()
# Passing a basename keeps paths stable even on Windows. The CLI still
# canonicalizes files for the import resolver.
execute_process(
  COMMAND "${EXE}" "${mode}" "${file}"
  WORKING_DIRECTORY "${dir}" INPUT_FILE "${input}" TIMEOUT "${LIMIT}"
  RESULT_VARIABLE status OUTPUT_VARIABLE stdout ERROR_VARIABLE stderr ENCODING UTF-8)

if(NOT status STREQUAL expected_exit)
  message(FATAL_ERROR "Exit mismatch for ${file}: expected ${expected_exit}, got ${status}\n${stdout}${stderr}")
endif()
file(REAL_PATH "${CASE}" canonical)
file(TO_NATIVE_PATH "${canonical}" native)
foreach(path IN ITEMS "${CASE}" "${canonical}" "${native}")
  string(REPLACE "${path}" "${file}" stderr "${stderr}")
endforeach()
foreach(stream IN ITEMS stdout stderr)
  string(REPLACE "\r\n" "\n" actual "${${stream}}")
  set(expected "${expected_${stream}}")
  if(NOT actual STREQUAL expected)
    message(FATAL_ERROR "${stream} mismatch for ${file}\n--- expected ---\n${expected}<EOF>\n--- actual ---\n${actual}<EOF>")
  endif()
endforeach()
