cmake_minimum_required(VERSION 3.18)
project(day_eleven LANGUAGES C)

find_package(Python REQUIRED COMPONENTS Interpreter Development.Module)

Python_add_library(day_eleven MODULE WITH_SOABI day_eleven.c)
target_compile_features(day_eleven PRIVATE c_std_11)
set_target_properties(day_eleven PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
)
