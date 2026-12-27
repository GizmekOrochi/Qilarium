file(GLOB_RECURSE sources CONFIGURE_DEPENDS core/qilarium/*.cpp)

add_library(qilarium_core STATIC ${sources})
add_library(Qilarium::Qilarium ALIAS qilarium_core)

target_include_directories(qilarium_core PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

target_link_libraries(qilarium_core PUBLIC Threads::Threads)

add_executable(qilarium core/main.cpp)
target_link_libraries(qilarium PRIVATE Qilarium::Qilarium)

set_target_properties(qilarium PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

foreach(t qilarium_core qilarium)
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
