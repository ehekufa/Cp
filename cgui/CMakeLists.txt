cmake_minimum_required(VERSION 3.22)
project(cgui VERSION 0.3.0 LANGUAGES C)

add_library(cgui STATIC src/cgui.c)
target_include_directories(cgui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(cgui PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED YES
    POSITION_INDEPENDENT_CODE YES
)
if(WIN32)
    target_link_libraries(cgui PUBLIC advapi32)
elseif(APPLE)
    find_library(COREFOUNDATION_FRAMEWORK CoreFoundation REQUIRED)
    target_link_libraries(cgui PUBLIC ${COREFOUNDATION_FRAMEWORK})
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(cgui_tests tests/test_cgui.c)
    target_link_libraries(cgui_tests PRIVATE cgui)
    # Keep assert-based checks active even when CI configures Release builds.
    target_compile_options(cgui_tests PRIVATE -UNDEBUG)
    add_test(NAME cgui_core COMMAND cgui_tests)
endif()
