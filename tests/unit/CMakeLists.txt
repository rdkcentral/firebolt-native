# Unit tests for core modules driven by MockTextTransport
# (success / error / timeout / subscription-cancellation paths per _meta/common)

find_package(GTest QUIET)

file(GLOB UNIT_TEST_SOURCES "test_unit_*.cpp")
# Extension module tests link their own shared libraries and are wired below.
list(FILTER UNIT_TEST_SOURCES EXCLUDE REGEX "test_unit_(nrdp|larboard)\\.cpp$")

if(GTest_FOUND AND UNIT_TEST_SOURCES)
    add_executable(firebolt_core_unit_tests ${UNIT_TEST_SOURCES})

    target_link_libraries(firebolt_core_unit_tests PRIVATE
        firebolt-core
        nlohmann_json::nlohmann_json
        GTest::gtest
        GTest::gtest_main
    )

    target_include_directories(firebolt_core_unit_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_SOURCE_DIR}/include
        # Internal headers exercised directly by unit tests (e.g. EventRegistry)
        ${CMAKE_SOURCE_DIR}/src/common/include
    )

    add_test(NAME firebolt_core_unit_tests COMMAND firebolt_core_unit_tests)
endif()

# Extension module unit tests (one executable per enabled extension library)
if(GTest_FOUND)
    if(FIREBOLT_BUILD_NRDP)
        add_executable(firebolt_nrdp_unit_tests test_unit_nrdp.cpp)
        target_link_libraries(firebolt_nrdp_unit_tests PRIVATE
            firebolt-nrdp
            nlohmann_json::nlohmann_json
            GTest::gtest
            GTest::gtest_main
        )
        target_include_directories(firebolt_nrdp_unit_tests PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}
            ${CMAKE_SOURCE_DIR}/include
        )
        add_test(NAME firebolt_nrdp_unit_tests COMMAND firebolt_nrdp_unit_tests)
    endif()

    if(FIREBOLT_BUILD_LARBOARD)
        add_executable(firebolt_larboard_unit_tests test_unit_larboard.cpp)
        target_link_libraries(firebolt_larboard_unit_tests PRIVATE
            firebolt-larboard
            nlohmann_json::nlohmann_json
            GTest::gtest
            GTest::gtest_main
        )
        target_include_directories(firebolt_larboard_unit_tests PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}
            ${CMAKE_SOURCE_DIR}/include
        )
        add_test(NAME firebolt_larboard_unit_tests COMMAND firebolt_larboard_unit_tests)
    endif()
endif()
