cmake_minimum_required(VERSION 3.12)
project(neon_vault LANGUAGES C)

if(NOT ANDROID OR NOT DEFINED NEON_GENERATED_C OR NOT DEFINED NEON_RUNTIME)
    message(FATAL_ERROR "Use tools/package-neon-vault-android.sh to build the Android game")
endif()

set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(PLATFORM Android CACHE STRING "" FORCE)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../../third_party/raylib" raylib)

add_library(neon_vault SHARED "${NEON_GENERATED_C}" "${NEON_RUNTIME}/ran_runtime.c" ../presentation.c)
target_include_directories(neon_vault PRIVATE "${NEON_RUNTIME}")
set_target_properties(neon_vault PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED YES C_EXTENSIONS NO)
target_compile_options(neon_vault PRIVATE -ffp-contract=off)
# Pull the NativeActivity entry point (and its android_main) from static Raylib.
# 16 KiB mapping support is required on newer Android devices.
target_link_options(neon_vault PRIVATE -Wl,--undefined=ANativeActivity_onCreate -Wl,-z,max-page-size=16384 -Wl,--no-undefined -Wl,--strip-debug)
target_link_libraries(neon_vault PRIVATE raylib dl)
