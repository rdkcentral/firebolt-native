# Integration tests
enable_testing()

# Find WebSocket++ and Asio for mock WebSocket server
find_package(WebSocket++ QUIET)
find_package(Asio QUIET)

# Mock WebSocket server (doesn't require GTest)
if(WebSocket++_FOUND AND Asio_FOUND)
    add_executable(mock_websocket_server
        mock_websocket_server.cpp
    )

    target_include_directories(mock_websocket_server PRIVATE
        ${WebSocket++_INCLUDE_DIRS}
        ${Asio_INCLUDE_DIRS}
    )
else()
    message(STATUS "WebSocket++ or Asio not found - skipping mock WebSocket server")
endif()

# Find gtest
find_package(GTest QUIET)

if(GTest_FOUND)
    # Core path integration tests (requires Eyil)
    if(BUILD_WITH_EYIL)
        add_executable(test_core_lifecycle
            test_core_lifecycle.cpp
        )

        target_link_libraries(test_core_lifecycle PRIVATE
            firebolt-core
            firebolt-common
            EyilProtocol::EyilProtocol
            firebolt-example-transport
            GTest::gtest
            GTest::gtest_main
        )

        target_include_directories(test_core_lifecycle PRIVATE
            ${CMAKE_SOURCE_DIR}/include
        )

        add_test(NAME test_core_lifecycle COMMAND test_core_lifecycle)
    endif()

    # Unified client buffer-transport unit tests (requires Eyil for the protobuf codec)
    if(BUILD_WITH_EYIL)
        add_executable(test_unified_client
            test_unified_client.cpp
        )

        target_link_libraries(test_unified_client PRIVATE
            firebolt-core
            firebolt-common
            EyilProtocol::EyilProtocol
            GTest::gtest
            GTest::gtest_main
        )

        target_include_directories(test_unified_client PRIVATE
            ${CMAKE_SOURCE_DIR}/include
        )

        add_test(NAME test_unified_client COMMAND test_unified_client)
    endif()

    # Core/secure transport parity integration tests (requires Eyil)
    if(BUILD_WITH_EYIL)
        add_executable(test_unified_lifecycle
            test_unified_lifecycle.cpp
        )

        target_link_libraries(test_unified_lifecycle PRIVATE
            firebolt-core
            firebolt-common
            EyilProtocol::EyilProtocol
            GTest::gtest
            GTest::gtest_main
        )

        target_include_directories(test_unified_lifecycle PRIVATE
            ${CMAKE_SOURCE_DIR}/include
        )

        add_test(NAME test_unified_lifecycle COMMAND test_unified_lifecycle)
    endif()

    # Crypto client integration test (requires Eyil for crypto.pb.h)
    if(BUILD_WITH_EYIL)
        add_executable(test_crypto_integration
            test_crypto_integration.cpp
        )

        target_link_libraries(test_crypto_integration PRIVATE
            firebolt-crypto-client
            EyilProtocol::EyilProtocol
            GTest::gtest
            GTest::gtest_main
        )

        target_include_directories(test_crypto_integration PRIVATE
            ${CMAKE_SOURCE_DIR}/include
            ${CMAKE_SOURCE_DIR}/src/crypto/client/include
        )

        add_test(NAME test_crypto_integration COMMAND test_crypto_integration)
    endif()

    # WebSocket transport integration tests (does not require Eyil)
    add_executable(test_websocket_lifecycle
        test_websocket_lifecycle.cpp
    )

    target_link_libraries(test_websocket_lifecycle PRIVATE
        firebolt-core
        firebolt-common
        GTest::gtest
        GTest::gtest_main
    )

    target_include_directories(test_websocket_lifecycle PRIVATE
        ${CMAKE_SOURCE_DIR}/include
    )

    add_test(NAME test_websocket_lifecycle COMMAND test_websocket_lifecycle)

    # ABI stability test (does not require Eyil)
    add_executable(test_abi_stability
        test_abi_stability.cpp
    )

    target_link_libraries(test_abi_stability PRIVATE
        firebolt-core
        firebolt-common
        GTest::gtest
        GTest::gtest_main
        ${CMAKE_DL_LIBS}
    )

    target_include_directories(test_abi_stability PRIVATE
        ${CMAKE_SOURCE_DIR}/include
        ${CMAKE_SOURCE_DIR}/tests/unit
    )

    add_test(NAME test_abi_stability COMMAND test_abi_stability)

    # Generated core module integration tests (does not require Eyil)
    foreach(module accessibility actions advertising appsession audio audiooutput device discovery display lifecycle2 localization metrics network presentation shared speechsynthesis stats texttospeech videooutput window)
        add_executable(test_core_${module}
            test_core_${module}.cpp
        )

        target_link_libraries(test_core_${module} PRIVATE
            firebolt-core
            firebolt-common
            firebolt-example-transport
            GTest::gtest
            GTest::gtest_main
        )

        target_include_directories(test_core_${module} PRIVATE
            ${CMAKE_SOURCE_DIR}/include
            ${CMAKE_SOURCE_DIR}/transports/example/include
        )

        add_test(NAME test_core_${module} COMMAND test_core_${module})
    endforeach()

    # Extension module integration tests (does not require Eyil)
    if(FIREBOLT_BUILD_NRDP)
        add_executable(test_extension_nrdp
            test_extension_nrdp.cpp
        )

        target_link_libraries(test_extension_nrdp PRIVATE
            firebolt-nrdp
            firebolt-example-transport
            GTest::gtest
            GTest::gtest_main
        )

        target_include_directories(test_extension_nrdp PRIVATE
            ${CMAKE_SOURCE_DIR}/include
            ${CMAKE_SOURCE_DIR}/transports/example/include
        )

        add_test(NAME test_extension_nrdp COMMAND test_extension_nrdp)
    endif()

    if(FIREBOLT_BUILD_LARBOARD)
        add_executable(test_extension_larboard
            test_extension_larboard.cpp
        )

        target_link_libraries(test_extension_larboard PRIVATE
            firebolt-larboard
            firebolt-example-transport
            GTest::gtest
            GTest::gtest_main
        )

        target_include_directories(test_extension_larboard PRIVATE
            ${CMAKE_SOURCE_DIR}/include
            ${CMAKE_SOURCE_DIR}/transports/example/include
        )

        add_test(NAME test_extension_larboard COMMAND test_extension_larboard)
    endif()
else()
    message(STATUS "GTest not found - skipping integration tests")
endif()
