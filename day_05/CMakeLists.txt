cmake_minimum_required(VERSION 3.18)
project(day_five LANGUAGES C)

find_package(Python REQUIRED COMPONENTS Interpreter Development.Module)

Python_add_library(day_five MODULE WITH_SOABI day_five.c)
target_compile_features(day_five PRIVATE c_std_11)
set_target_properties(day_five PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
)
