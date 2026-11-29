cmake_minimum_required(VERSION 3.22)
project(RnH26NYTests LANGUAGES C)

include(CTest)
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../cgui" "${CMAKE_CURRENT_BINARY_DIR}/cgui")

add_executable(rnh26ny_cgui_smoke RnH26NY.c)
target_link_libraries(rnh26ny_cgui_smoke PRIVATE cgui)
add_test(NAME rnh26ny_cgui_smoke COMMAND rnh26ny_cgui_smoke)
