cmake_minimum_required(VERSION 3.15)

# Core library with all proxy engine components
add_library(pulse-core-lib STATIC
    src/listener.c
    src/event_loop.c
    src/balancer.c
    src/proxy.c
    src/logger.c
)

target_include_directories(pulse-core-lib
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    PRIVATE
        ${CMAKE_SOURCE_DIR}/config/include
        ${CMAKE_SOURCE_DIR}/health/include
)

target_link_libraries(pulse-core-lib
    PUBLIC
        Threads::Threads
    PRIVATE
        pulse-config
        pulse-health
)

# Main executable
add_executable(pulse-core
    src/main.c
)

target_include_directories(pulse-core
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CMAKE_SOURCE_DIR}/config/include
        ${CMAKE_SOURCE_DIR}/health/include
)

target_link_libraries(pulse-core
    PRIVATE
        pulse-core-lib
        pulse-config
        pulse-health
        Threads::Threads
)

# Set output name
set_target_properties(pulse-core PROPERTIES
    OUTPUT_NAME "pulse-core"
)

# Installation rules
install(TARGETS pulse-core
    RUNTIME DESTINATION bin
)

install(DIRECTORY include/
    DESTINATION include/pulse
    FILES_MATCHING PATTERN "*.h"
)
