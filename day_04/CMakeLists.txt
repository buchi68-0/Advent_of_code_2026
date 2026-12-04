cmake_minimum_required(VERSION 3.18)
project(day_four LANGUAGES C)

find_package(Python REQUIRED COMPONENTS Interpreter Development.Module)

Python_add_library(day_four MODULE WITH_SOABI day_four.c)
target_compile_features(day_four PRIVATE c_std_11)
set_target_properties(day_four PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
)
