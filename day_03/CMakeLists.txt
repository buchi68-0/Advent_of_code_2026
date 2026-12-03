cmake_minimum_required(VERSION 3.18)
project(day_three LANGUAGES C)

find_package(Python REQUIRED COMPONENTS Interpreter Development.Module)

Python_add_library(day_three MODULE WITH_SOABI day_three.c)
target_compile_features(day_three PRIVATE c_std_11)
set_target_properties(day_three PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
)
