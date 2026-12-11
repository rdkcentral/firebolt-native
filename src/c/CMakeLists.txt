cmake_minimum_required(VERSION 3.15)

# C API library that wraps the C++ implementation
add_library(firebolt-c SHARED
    firebolt_client.cpp
    firebolt_transport.cpp
    # Manual implementations (pilot) - these match the async callback pattern
    firebolt_accessibility.cpp
    firebolt_advertising.cpp
    firebolt_discovery.cpp
    # Generated C API implementations from tools/generate_c_implementations.py
    firebolt_actions.cpp
    firebolt_appsession.cpp
    firebolt_audio.cpp
    firebolt_audiooutput.cpp
    firebolt_device.cpp
    firebolt_display.cpp
    firebolt_lifecycle2.cpp
    firebolt_localization.cpp
    firebolt_metrics.cpp
    firebolt_network.cpp
    firebolt_presentation.cpp
    firebolt_speechsynthesis.cpp
    firebolt_stats.cpp
    firebolt_texttospeech.cpp
    firebolt_videooutput.cpp
    firebolt_window.cpp
)

target_include_directories(firebolt-c PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/src/c
    ${CMAKE_SOURCE_DIR}/transports/websocket/include
    ${CMAKE_SOURCE_DIR}/transports/secure/include
)

target_link_libraries(firebolt-c PRIVATE
    firebolt-core-client
    firebolt-common
    firebolt-core-transport
    ssl
    crypto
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
