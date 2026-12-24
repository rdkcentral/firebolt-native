# CMakeLists.txt for core surface

cmake_minimum_required(VERSION 3.20)

# Read SO_VERSION from surface directory
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/SO_VERSION" SO_VERSION_FILE)
string(STRIP "${SO_VERSION_FILE}" SO_VERSION)

# Collect all module source files (flat structure)
file(GLOB MODULE_SOURCES
    "*.cpp"
)

# Create single core library
add_library(firebolt-core SHARED
    ${MODULE_SOURCES}
)

# Set library version
set_target_properties(firebolt-core PROPERTIES
    VERSION ${SO_VERSION}.0.0
    SOVERSION ${SO_VERSION}
)

# Include directories
target_include_directories(firebolt-core
    PUBLIC
        ${CMAKE_SOURCE_DIR}/include
)

# Link libraries
# firebolt-common is an implementation detail of firebolt-core: keep the link
# PRIVATE so consumers resolve common symbols from libfirebolt-core itself.
target_link_libraries(firebolt-core
    PRIVATE
        firebolt-common
)

# Static archives only pull in referenced members, which would omit public
# common types that no core module currently uses (for example IntOperation).
# Include the whole common archive so every public runtime object is deployed
# as part of libfirebolt-core.
target_link_options(firebolt-core PRIVATE
    "LINKER:--whole-archive"
    "$<TARGET_FILE:firebolt-common>"
    "LINKER:--no-whole-archive"
)

# Buffer transport (protobuf envelope) support requires the Eyil protocol
if(BUILD_WITH_EYIL)
    target_link_libraries(firebolt-core
        PRIVATE
            EyilProtocol::EyilProtocol
    )
    target_compile_definitions(firebolt-core
        PRIVATE
            FIREBOLT_CLIENT_BUFFER_TRANSPORT
    )
endif()

install(TARGETS firebolt-core
    LIBRARY DESTINATION lib
    COMPONENT Runtime
)
