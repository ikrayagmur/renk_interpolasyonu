cmake_minimum_required(VERSION 3.10)
project(ders4_es2 C)
set(CMAKE_C_STANDARD 99)

find_package(PkgConfig REQUIRED)
pkg_check_modules(GLFW3 REQUIRED glfw3)

add_executable(ders4 ders4.c)
target_include_directories(ders4 PRIVATE ${GLFW3_INCLUDE_DIRS})
target_link_libraries(ders4 PRIVATE ${GLFW3_LIBRARIES} GLESv2 dl pthread m)
