cmake_minimum_required(VERSION 3.20)

project(OC_Lab4 C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_compile_options(-Wall -Wextra)

add_library(rectangles SHARED library.c)
target_link_libraries(rectangles PRIVATE m)

add_library(trapezoids SHARED library.c)
target_compile_definitions(trapezoids PRIVATE USE_TRAPEZOIDS)
target_link_libraries(trapezoids PRIVATE m)

add_executable(program1 program1.c)
target_link_libraries(program1 PRIVATE rectangles)
set_target_properties(program1 PROPERTIES BUILD_RPATH_USE_ORIGIN TRUE)

add_executable(program2 program2.c)
target_link_libraries(program2 PRIVATE ${CMAKE_DL_LIBS})
add_dependencies(program2 rectangles trapezoids)
