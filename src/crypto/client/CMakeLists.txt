# Crypto client library
#
# Sources are compiled once into an OBJECT library so that:
#  - the SHARED library can hide all non-FIREBOLT_CRYPTO_API symbols
#    (adapter, impl classes, template internals) from its dynamic symbol table
#  - the unit tests can still exercise internal headers (Adapter.h,
#    CryptoClientImpl.h, OperationImpl.h) without those internals leaking
#    into the public ABI
add_library(firebolt_crypto_client_objects OBJECT
    src/CryptoClient.cpp
    src/CryptoClientImpl.cpp
    src/CryptoOperation.cpp
    src/SharedBuffer.cpp
    src/Errors.cpp
    src/Adapter.cpp
)

target_include_directories(firebolt_crypto_client_objects
    PUBLIC
        include
        ${CMAKE_SOURCE_DIR}/include
    PRIVATE
        src
)

target_link_libraries(firebolt_crypto_client_objects PUBLIC
    EyilProtocol::EyilProtocol
)

# Only FIREBOLT_CRYPTO_API-marked symbols form the public ABI.
target_compile_definitions(firebolt_crypto_client_objects PRIVATE
    FIREBOLT_CRYPTO_BUILDING=1
)

if(NOT MSVC)
    target_compile_options(firebolt_crypto_client_objects PRIVATE
        -fvisibility=hidden
    )
endif()

set_target_properties(firebolt_crypto_client_objects PROPERTIES
    POSITION_INDEPENDENT_CODE ON
)

add_library(firebolt-crypto-client SHARED)
target_link_libraries(firebolt-crypto-client PUBLIC
    firebolt_crypto_client_objects
)

# SOVERSION tracks the crypto API ABI version (1 = v1 interface). Bump it when
# a new interface version ships; the dynamic linker then enforces compatibility.
set_target_properties(firebolt-crypto-client PROPERTIES
    VERSION 1.0.0
    SOVERSION 1
)

target_include_directories(firebolt-crypto-client PUBLIC
    include
    ${CMAKE_SOURCE_DIR}/include
)

# Unit tests
find_package(GTest QUIET)

if(GTest_FOUND)
    add_executable(test_crypto_client
        tests/unit/test_client.cpp
        tests/unit/test_operations.cpp
        tests/unit/test_shared_buffer.cpp
        tests/unit/test_adapter.cpp
    )

    target_link_libraries(test_crypto_client PRIVATE
        firebolt_crypto_client_objects
        EyilProtocol::EyilProtocol
        GTest::gtest
        GTest::gtest_main
    )

    target_include_directories(test_crypto_client PRIVATE
        include
        src
        ${CMAKE_SOURCE_DIR}/include
    )

    add_test(NAME test_crypto_client COMMAND test_crypto_client)
else()
    message(STATUS "GTest not found - skipping crypto client unit tests")
endif()
