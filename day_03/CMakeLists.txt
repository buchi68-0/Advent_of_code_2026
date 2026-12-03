cmake_minimum_required(VERSION 3.18)
project(day_two LANGUAGES C)

find_package(Python REQUIRED COMPONENTS Interpreter Development.Module)

Python_add_library(day_two MODULE WITH_SOABI day_two.c)
target_compile_features(day_two PRIVATE c_std_11)
set_target_properties(day_two PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
)
