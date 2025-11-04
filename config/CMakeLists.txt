cmake_minimum_required(VERSION 3.15)

# Config library
add_library(pulse-config STATIC
    src/parser.c
)

target_include_directories(pulse-config
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Set output name
set_target_properties(pulse-config PROPERTIES
    OUTPUT_NAME "pulse-config"
)
