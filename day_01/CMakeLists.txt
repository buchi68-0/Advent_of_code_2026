cmake_minimum_required(VERSION 3.18)
project(day_one LANGUAGES C)

find_package(Python REQUIRED COMPONENTS Interpreter Development.Module)

Python_add_library(day_one MODULE WITH_SOABI day_one.c)
target_compile_features(day_one PRIVATE c_std_11)
set_target_properties(day_one PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
)
