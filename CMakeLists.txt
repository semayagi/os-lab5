cmake_minimum_required(VERSION 3.20)
project(os_lab5 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)
add_compile_options(-Wall -Wextra)

add_library(implementation1 SHARED inc/lib1.c)
add_library(implementation2 SHARED inc/lib2.c)

target_include_directories(implementation1 PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/inc")
target_include_directories(implementation2 PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/inc")

if(UNIX AND NOT APPLE)
    target_link_libraries(implementation1 PRIVATE m)
endif()

add_executable(program1 inc/program1.c)
target_link_libraries(program1 PRIVATE implementation1)

add_executable(program2 inc/program2.c)
if(CMAKE_DL_LIBS)
    target_link_libraries(program2 PRIVATE "${CMAKE_DL_LIBS}")
endif()

# Keep the link-time dependency of program1 discoverable beside the executable.
if(UNIX)
    set_target_properties(program1 PROPERTIES BUILD_RPATH "$ORIGIN")
endif()
