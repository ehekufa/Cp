cmake_minimum_required(VERSION 3.22.1)
project(CpH26NYAndroid LANGUAGES C)

get_filename_component(REPO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../../../" ABSOLUTE)
set(BUILD_TESTING OFF CACHE BOOL "Disable desktop-only cgui tests for Android" FORCE)
add_subdirectory("${REPO_ROOT}/cgui" "${CMAKE_CURRENT_BINARY_DIR}/cgui-build")

add_library(cgui_jni SHARED cgui_jni.c)
target_include_directories(cgui_jni PRIVATE "${REPO_ROOT}/cgui/include")
target_link_libraries(cgui_jni PRIVATE cgui log)
