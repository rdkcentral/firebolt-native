# CMakeLists.txt for the Larboard extension module

cmake_minimum_required(VERSION 3.20)

# Read SO_VERSION from module directory
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/SO_VERSION" SO_VERSION_FILE)
string(STRIP "${SO_VERSION_FILE}" SO_VERSION)

add_library(firebolt-larboard SHARED
    Larboard.cpp
)

set_target_properties(firebolt-larboard PROPERTIES
    VERSION ${SO_VERSION}.0.0
    SOVERSION ${SO_VERSION}
)

target_include_directories(firebolt-larboard
    PUBLIC
        ${CMAKE_SOURCE_DIR}/include
)

target_link_libraries(firebolt-larboard
    PUBLIC
        firebolt-core
        firebolt-common
)

install(TARGETS firebolt-larboard
    LIBRARY DESTINATION lib
    COMPONENT Runtime
)
