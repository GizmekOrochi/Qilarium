file(GLOB_RECURSE sources CONFIGURE_DEPENDS core/novac/*.cpp)

add_library(novac_core STATIC ${sources})
add_library(NovaC::NovaC ALIAS novac_core)

target_include_directories(novac_core PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

target_link_libraries(novac_core PUBLIC Threads::Threads)

add_executable(novac core/main.cpp)
target_link_libraries(novac PRIVATE NovaC::NovaC)

set_target_properties(novac PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

foreach(t novac_core novac)
    if(MSVC)
        target_compile_options(${t} PRIVATE
            /W4 /bigobj /utf-8 /Zc:__cplusplus
        )
    else()
        target_compile_options(${t} PRIVATE -Wall -Wextra)
    endif()
endforeach()

install(TARGETS novac_core novac
    ARCHIVE DESTINATION lib
    RUNTIME DESTINATION bin
)

install(DIRECTORY include/
    DESTINATION include
    FILES_MATCHING PATTERN "*.hpp"
)

if(MSVC)
  target_link_options(novac PRIVATE /STACK:8388608)
endif()
