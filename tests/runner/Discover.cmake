# Register each program separately so CTest can filter, time and rerun it.
set(case_runner "${CMAKE_CURRENT_LIST_DIR}/RunCase.cmake")
set(empty_input "${CMAKE_CURRENT_BINARY_DIR}/empty.stdin")
file(WRITE "${empty_input}" "")

foreach(suite IN ITEMS ui run-pass run-fail regression stress performance)
  file(GLOB_RECURSE programs CONFIGURE_DEPENDS
       RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}/${suite}" "${CMAKE_CURRENT_SOURCE_DIR}/${suite}/*.qlm")
  if(NOT programs)
    message(FATAL_ERROR "No programs in tests/${suite}")
  endif()

  # Fail on a mistyped or abandoned expectation instead of silently ignoring it.
  file(GLOB_RECURSE sidecars CONFIGURE_DEPENDS
       "${CMAKE_CURRENT_SOURCE_DIR}/${suite}/*.stdin"
       "${CMAKE_CURRENT_SOURCE_DIR}/${suite}/*.stdout"
       "${CMAKE_CURRENT_SOURCE_DIR}/${suite}/*.stderr")
  foreach(sidecar IN LISTS sidecars)
    string(REGEX REPLACE "[.](stdin|stdout|stderr)$" ".qlm" source "${sidecar}")
    if(NOT EXISTS "${source}")
      message(FATAL_ERROR "Orphaned fixture: ${sidecar}")
    endif()
  endforeach()

  foreach(program IN LISTS programs)
    string(REGEX REPLACE "\\.qlm$" "" stem "${program}")
    string(REPLACE "/" "." id "${stem}")
    set(name "qlm.${suite}.${id}")
    set(labels qlm "${suite}")
    if(program MATCHES "^([^/]+)/")
      list(APPEND labels "${CMAKE_MATCH_1}")
    endif()
    set(limit 15)
    if(suite MATCHES "^(stress|performance)$")
      set(limit 120)
    endif()
    math(EXPR total_timeout "${limit} + 5")
    add_test(NAME "${name}"
      COMMAND "${CMAKE_COMMAND}" "-DEXE=$<TARGET_FILE:qilarium>"
        "-DCASE=${CMAKE_CURRENT_SOURCE_DIR}/${suite}/${program}"
        "-DSUITE=${suite}" "-DEMPTY=${empty_input}" "-DLIMIT=${limit}" -P "${case_runner}")
    set_tests_properties("${name}" PROPERTIES LABELS "${labels}" TIMEOUT "${total_timeout}")
  endforeach()
endforeach()

add_test(NAME runner.contract
  COMMAND "${CMAKE_COMMAND}" "-DEXE=$<TARGET_FILE:qilarium>" "-DEMPTY=${empty_input}"
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/runner-check" -P "${CMAKE_CURRENT_LIST_DIR}/SelfTest.cmake")
set_tests_properties(runner.contract PROPERTIES LABELS "runner" TIMEOUT 60)
