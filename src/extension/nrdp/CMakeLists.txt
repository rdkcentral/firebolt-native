# CMakeLists.txt for the NRDP extension module

cmake_minimum_required(VERSION 3.20)

# Read SO_VERSION from module directory
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/SO_VERSION" SO_VERSION_FILE)
string(STRIP "${SO_VERSION_FILE}" SO_VERSION)

add_library(firebolt-nrdp SHARED
    NRDP.cpp
)

set_target_properties(firebolt-nrdp PROPERTIES
    VERSION ${SO_VERSION}.0.0
    SOVERSION ${SO_VERSION}
)

target_include_directories(firebolt-nrdp
    PUBLIC
        ${CMAKE_SOURCE_DIR}/include
)

target_link_libraries(firebolt-nrdp
    PUBLIC
        firebolt-core
    PRIVATE
        # Internal common helpers (detail/Payload.h) used by NRDP.cpp; common
        # symbols themselves resolve from libfirebolt-core at runtime.
        nlohmann_json::nlohmann_json
)

target_include_directories(firebolt-nrdp
    PRIVATE
        ${CMAKE_SOURCE_DIR}/src/common/include
)

install(TARGETS firebolt-nrdp
    LIBRARY DESTINATION lib
    COMPONENT Runtime
)
