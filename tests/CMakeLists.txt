file(GLOB_RECURSE sources CONFIGURE_DEPENDS *.cpp)
add_executable(qilarium_tests ${sources})
target_include_directories(qilarium_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(qilarium_tests PRIVATE qilarium_cli)
if(MSVC)
  target_compile_options(qilarium_tests PRIVATE /bigobj /utf-8 /Zc:__cplusplus)
endif()
add_test(NAME cpp COMMAND qilarium_tests)
add_test(NAME layout COMMAND ${CMAKE_COMMAND} -DROOT=${PROJECT_SOURCE_DIR} -P ${CMAKE_CURRENT_SOURCE_DIR}/layout.cmake)
option(QILARIUM_REQUIRE_SHELL "Fail configuration if CLI tests cannot be registered" OFF)
find_program(QILARIUM_SHELL NAMES bash sh)
if(QILARIUM_SHELL AND EXISTS "${QILARIUM_SHELL}")
  add_test(NAME cli COMMAND "${QILARIUM_SHELL}" "${CMAKE_CURRENT_SOURCE_DIR}/cli/commands.sh" $<TARGET_FILE:qilarium>)
  set_tests_properties(cli PROPERTIES WORKING_DIRECTORY "${CMAKE_BINARY_DIR}")
elseif(QILARIUM_REQUIRE_SHELL)
  message(FATAL_ERROR "CLI tests require Bash or sh. Check QILARIUM_SHELL.")
else()
  message(WARNING "CLI tests require Bash or sh")
endif()

if(MSVC)
  target_link_options(qilarium_tests PRIVATE /STACK:8388608)
endif()

# The compiler driver is optional: interpreter-only builds do not need LLVM.
find_program(QILARIUM_CLANG_DRIVER NAMES clang++)
if(QILARIUM_SHELL AND QILARIUM_CLANG_DRIVER)
  add_test(NAME compile.embedded COMMAND "${QILARIUM_SHELL}"
    "${CMAKE_CURRENT_SOURCE_DIR}/cli/compile.sh" $<TARGET_FILE:qilarium> "${QILARIUM_CLANG_DRIVER}")
  set_tests_properties(compile.embedded PROPERTIES LABELS "cli;compile" TIMEOUT 180)
endif()

set_tests_properties(cpp PROPERTIES LABELS "cpp")
set_tests_properties(layout PROPERTIES LABELS "layout")
if(TEST cli)
  set_tests_properties(cli PROPERTIES LABELS "cli" TIMEOUT 180)
endif()
include(runner/Discover.cmake)

add_test(NAME distribution
  COMMAND "${CMAKE_COMMAND}" "-DBUILD_DIR=${CMAKE_BINARY_DIR}" "-DCONFIG=$<CONFIG>"
    "-DEXE=$<TARGET_FILE_NAME:qilarium>" "-DLIB=$<TARGET_FILE_NAME:qilarium_core>"
    "-DFIXTURE=${CMAKE_CURRENT_SOURCE_DIR}/regression/branch-isolation"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/runner/Distribution.cmake")
set_tests_properties(distribution PROPERTIES LABELS "distribution" TIMEOUT 90)
