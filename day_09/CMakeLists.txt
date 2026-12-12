cmake_minimum_required(VERSION 3.18)
project(day_nine LANGUAGES C)

find_package(Python REQUIRED COMPONENTS Interpreter Development.Module)
find_package(Threads REQUIRED)

Python_add_library(day_nine MODULE WITH_SOABI day_nine.c)
target_compile_features(day_nine PRIVATE c_std_11)
target_link_libraries(day_nine PRIVATE Threads::Threads)
set_target_properties(day_nine PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
)
