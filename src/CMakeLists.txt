file(GLOB_RECURSE sources CONFIGURE_DEPENDS core/qilarium/*.cpp)

add_library(qilarium_core STATIC ${sources})
add_library(Qilarium::Qilarium ALIAS qilarium_core)

target_include_directories(qilarium_core PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

target_link_libraries(qilarium_core PUBLIC Threads::Threads)

file(GLOB_RECURSE cli_sources CONFIGURE_DEPENDS core/cli/*.cpp)
# Internal CLI modules are shared by the process entry point and in-process tests.
# Only the language runtime belongs to the installed SDK.
add_library(qilarium_cli STATIC ${cli_sources})
target_include_directories(qilarium_cli PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/core>)
target_link_libraries(qilarium_cli PUBLIC Qilarium::Qilarium)

add_executable(qilarium core/main.cpp)
target_link_libraries(qilarium PRIVATE qilarium_cli)

# Build-tree SDK fallback; installed executables first look beside their own bin directory.
target_compile_definitions(qilarium_cli PRIVATE
    QILARIUM_BUILD_INCLUDE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/include"
    QILARIUM_BUILD_RUNTIME_LIBRARY="$<TARGET_FILE:qilarium_core>"
)

set_target_properties(qilarium PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

foreach(t qilarium_core qilarium_cli qilarium)
    if(MSVC)
        target_compile_options(${t} PRIVATE
            /W4 /bigobj /utf-8 /Zc:__cplusplus
        )
    else()
        target_compile_options(${t} PRIVATE -Wall -Wextra)
    endif()
endforeach()

install(TARGETS qilarium_core qilarium
    ARCHIVE DESTINATION lib
    RUNTIME DESTINATION bin
)

install(DIRECTORY include/
    DESTINATION include
    FILES_MATCHING PATTERN "*.hpp"
)

if(MSVC)
  target_link_options(qilarium PRIVATE /STACK:8388608)
endif()
