# CMakeLists.txt for Larboard module

cmake_minimum_required(VERSION 3.20)
project(Larboard)

# Read SO_VERSION from surface directory
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/SO_VERSION" SO_VERSION_FILE)
string(STRIP "${SO_VERSION_FILE}" SO_VERSION)

# Create library
add_library(larboard
    src/Larboard.cpp
)

# Set library version
set_target_properties(larboard PROPERTIES
    VERSION ${SO_VERSION}.0.0
    SOVERSION ${SO_VERSION}
)

# Include directories
target_include_directories(larboard
    PUBLIC
        ${CMAKE_SOURCE_DIR}/include
)

# Link libraries
target_link_libraries(larboard
    PUBLIC
        firebolt-core-client
        firebolt-common
)
