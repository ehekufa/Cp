cmake_minimum_required(VERSION 3.22.1)
project(CpH26NYAndroid LANGUAGES C)

get_filename_component(REPO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../../../" ABSOLUTE)
set(BUILD_TESTING OFF CACHE BOOL "Disable desktop-only cgui tests for Android" FORCE)
add_subdirectory("${REPO_ROOT}/cgui" "${CMAKE_CURRENT_BINARY_DIR}/cgui-build")

add_library(cgui_jni SHARED cgui_jni.c cgui_gl.c)
target_include_directories(cgui_jni PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}" "${REPO_ROOT}/cgui/include" "${REPO_ROOT}/include" "${REPO_ROOT}/third_party/stb")
set(CPLUS_COMPILER_LIBRARY "${CMAKE_CURRENT_SOURCE_DIR}/../../../build/generated/rustJniLibs/${ANDROID_ABI}/libcplus.so")
if(NOT EXISTS "${CPLUS_COMPILER_LIBRARY}")
    message(FATAL_ERROR "Rust C+ runtime library not built: ${CPLUS_COMPILER_LIBRARY}")
endif()
add_library(cplus SHARED IMPORTED)
set_target_properties(cplus PROPERTIES
    IMPORTED_LOCATION "${CPLUS_COMPILER_LIBRARY}"
    IMPORTED_NO_SONAME TRUE
)
target_link_libraries(cgui_jni PRIVATE cgui cplus log android GLESv3 m)
