cmake_minimum_required(VERSION 3.18)
project(day_ten LANGUAGES C)

find_package(Python REQUIRED COMPONENTS Interpreter Development.Module)

Python_add_library(day_ten MODULE WITH_SOABI day_ten.c)
target_compile_features(day_ten PRIVATE c_std_11)
set_target_properties(day_ten PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
)
