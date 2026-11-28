cmake_minimum_required(VERSION 3.22)
project(CpH26NYTests LANGUAGES C)

include(CTest)
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../cgui" "${CMAKE_CURRENT_BINARY_DIR}/cgui")

add_executable(cph26ny_cgui_smoke CpH26NY.c)
target_link_libraries(cph26ny_cgui_smoke PRIVATE cgui)
add_test(NAME cph26ny_cgui_smoke COMMAND cph26ny_cgui_smoke)
