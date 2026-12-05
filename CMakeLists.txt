cmake_minimum_required(VERSION 3.18)
project(advent_of_code_2026 LANGUAGES C)

set(AOC_DAY "" CACHE STRING "Build only this day (for example: day_01)")
option(DEBUG "Enable debug compilation flags" OFF)

if(DEBUG)
    add_compile_options(-g)
endif()

file(GLOB day_directories CONFIGURE_DEPENDS LIST_DIRECTORIES true
    "${CMAKE_CURRENT_SOURCE_DIR}/day_*"
)

set(available_days)
foreach(day_directory IN LISTS day_directories)
    if(IS_DIRECTORY "${day_directory}" AND EXISTS "${day_directory}/CMakeLists.txt")
        get_filename_component(day_name "${day_directory}" NAME)
        list(APPEND available_days "${day_name}")
    endif()
endforeach()

if(AOC_DAY)
    if(NOT AOC_DAY IN_LIST available_days)
        list(JOIN available_days ", " available_days_text)
        message(FATAL_ERROR
            "AOC_DAY='${AOC_DAY}' is not a day with a CMakeLists.txt. "
            "Available days: ${available_days_text}"
        )
    endif()
    set(days_to_build "${AOC_DAY}")
else()
    set(days_to_build "${available_days}")
endif()

foreach(day IN LISTS days_to_build)
    add_subdirectory("${day}")
endforeach()
