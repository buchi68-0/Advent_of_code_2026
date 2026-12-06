cmake_minimum_required(VERSION 3.18)
project(day_six LANGUAGES C)

find_package(Python REQUIRED COMPONENTS Interpreter Development.Module)

Python_add_library(day_six MODULE WITH_SOABI day_six.c)
target_compile_features(day_six PRIVATE c_std_11)
set_target_properties(day_six PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
)
