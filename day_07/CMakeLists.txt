cmake_minimum_required(VERSION 3.18)
project(day_seven LANGUAGES C)

find_package(Python REQUIRED COMPONENTS Interpreter Development.Module NumPy)

Python_add_library(day_seven MODULE WITH_SOABI day_seven.c)
target_compile_features(day_seven PRIVATE c_std_11)

target_include_directories(day_seven PRIVATE
    ${Python_NumPy_INCLUDE_DIRS}
)

set_target_properties(day_seven PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
)
