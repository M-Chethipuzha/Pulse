cmake_minimum_required(VERSION 3.15)

# Health checker library
add_library(pulse-health STATIC
    src/checker.c
)

target_include_directories(pulse-health
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(pulse-health
    PRIVATE
        Threads::Threads
)

# Set output name
set_target_properties(pulse-health PROPERTIES
    OUTPUT_NAME "pulse-health"
)
