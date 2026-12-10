cmake_minimum_required(VERSION 3.15)

# C API tests
# These are C++ test files that test the C API wrapper library from C++

# Test for Accessibility C API
add_executable(test_c_accessibility
    test_accessibility.cpp
)

target_include_directories(test_c_accessibility PRIVATE
    ${CMAKE_SOURCE_DIR}/include
)

target_link_libraries(test_c_accessibility PRIVATE
    firebolt-c
)

# Add to test suite
add_test(NAME test_c_accessibility COMMAND test_c_accessibility)

# Test for Device C API
add_executable(test_c_device
    test_device.cpp
)

target_include_directories(test_c_device PRIVATE
    ${CMAKE_SOURCE_DIR}/include
)

target_link_libraries(test_c_device PRIVATE
    firebolt-c
)

# Add to test suite
add_test(NAME test_c_device COMMAND test_c_device)
