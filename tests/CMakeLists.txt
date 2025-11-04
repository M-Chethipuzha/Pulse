cmake_minimum_required(VERSION 3.15)

# Simple test framework (no external dependencies)
include_directories(
    ${CMAKE_SOURCE_DIR}/core/include
    ${CMAKE_SOURCE_DIR}/config/include
    ${CMAKE_SOURCE_DIR}/health/include
)

# Test utilities
add_library(test-utils STATIC
    utils/test_framework.c
)

target_include_directories(test-utils
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/utils
)

# Unit tests
add_executable(test-balancer
    unit/test_balancer.c
)

target_link_libraries(test-balancer
    PRIVATE
        pulse-core-lib
        test-utils
        Threads::Threads
)

add_executable(test-listener
    unit/test_listener.c
)

target_link_libraries(test-listener
    PRIVATE
        pulse-core-lib
        test-utils
        Threads::Threads
)

add_executable(test-logger
    unit/test_logger.c
)

target_link_libraries(test-logger
    PRIVATE
        pulse-core-lib
        test-utils
        Threads::Threads
)

# Integration tests
add_executable(test-reliability
    integration/test_reliability.c
)

target_link_libraries(test-reliability
    PRIVATE
        pulse-core-lib
        pulse-config
        pulse-health
        test-utils
        Threads::Threads
)

add_executable(test-availability
    integration/test_availability.c
)

target_link_libraries(test-availability
    PRIVATE
        pulse-core-lib
        pulse-config
        pulse-health
        test-utils
        Threads::Threads
)

# Add tests to CTest
add_test(NAME BalancerTests COMMAND test-balancer)
add_test(NAME ListenerTests COMMAND test-listener)
add_test(NAME LoggerTests COMMAND test-logger)
add_test(NAME ReliabilityTests COMMAND test-reliability)
add_test(NAME AvailabilityTests COMMAND test-availability)

# Set test properties
set_tests_properties(BalancerTests PROPERTIES TIMEOUT 30)
set_tests_properties(ListenerTests PROPERTIES TIMEOUT 30)
set_tests_properties(LoggerTests PROPERTIES TIMEOUT 30)
set_tests_properties(ReliabilityTests PROPERTIES TIMEOUT 60)
set_tests_properties(AvailabilityTests PROPERTIES TIMEOUT 60)
