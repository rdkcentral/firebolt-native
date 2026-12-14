# CMakeLists.txt for extension surface

cmake_minimum_required(VERSION 3.20)

# Read SO_VERSION from surface directory
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/SO_VERSION" SO_VERSION_FILE)
string(STRIP "${SO_VERSION_FILE}" SO_VERSION)

# Collect all extension source files (flat structure)
file(GLOB EXTENSION_SOURCES
    "*.cpp"
)

# Create single extension library
add_library(firebolt-extensions SHARED
    ${EXTENSION_SOURCES}
)

# Set library version
set_target_properties(firebolt-extensions PROPERTIES
    VERSION ${SO_VERSION}.0.0
    SOVERSION ${SO_VERSION}
)

# Include directories
target_include_directories(firebolt-extensions
    PUBLIC
        ${CMAKE_SOURCE_DIR}/include
)

# Link libraries
target_link_libraries(firebolt-extensions
    PUBLIC
        firebolt-core
        firebolt-common
)
