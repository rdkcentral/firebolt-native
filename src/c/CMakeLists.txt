cmake_minimum_required(VERSION 3.15)

# C API library that wraps the C++ implementation
add_library(firebolt-c SHARED
    firebolt_client.cpp
    firebolt_transport.cpp
    # Generated C API implementations (will be added as they're generated)
    # firebolt_accessibility.cpp
    # firebolt_device.cpp
    # ... other generated files
)

target_include_directories(firebolt-c PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/src/c
)

target_link_libraries(firebolt-c PRIVATE
    firebolt-core-client
    firebolt-common
)

# Set C++ standard (the library is C++ that wraps C++ implementation)
set_target_properties(firebolt-c PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
)

# Set output name
set_target_properties(firebolt-c PROPERTIES
    OUTPUT_NAME firebolt-c
    VERSION 1.0.0
    SOVERSION 1
)

# Install the library
install(TARGETS firebolt-c
    LIBRARY DESTINATION lib
    RUNTIME DESTINATION bin
    ARCHIVE DESTINATION lib
)

# Install C headers
install(DIRECTORY ${CMAKE_SOURCE_DIR}/include/firebolt/c/
    DESTINATION include/firebolt/c
    FILES_MATCHING PATTERN "*.h"
)

# Install generated C headers (when they exist)
install(DIRECTORY ${CMAKE_SOURCE_DIR}/include/firebolt/c/
    DESTINATION include/firebolt/c
    FILES_MATCHING PATTERN "*.h"
    OPTIONAL
)
