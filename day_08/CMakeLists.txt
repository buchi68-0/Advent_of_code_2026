cmake_minimum_required(VERSION 3.18)
project(day_eight LANGUAGES C)

find_package(Python REQUIRED COMPONENTS Interpreter Development.Module)

Python_add_library(day_eight MODULE WITH_SOABI day_eight.c)
target_compile_features(day_eight PRIVATE c_std_11)
set_target_properties(day_eight PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
)
