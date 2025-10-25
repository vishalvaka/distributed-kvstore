cmake_minimum_required(VERSION 3.15)

# Find Google Test
find_package(GTest QUIET)

if(NOT GTest_FOUND)
    message(STATUS "GTest not found, tests will not be built")
    return()
endif()

include_directories(${GTEST_INCLUDE_DIRS})

# Storage tests
add_executable(storage_tests
    test_hash_table.cpp
    test_lru_cache.cpp
    test_wal.cpp
)
target_link_libraries(storage_tests
    kvstore_storage
    kvstore_common
    GTest::GTest
    GTest::Main
)

# Network tests
add_executable(network_tests
    test_protocol.cpp
)
target_link_libraries(network_tests
    kvstore_network
    kvstore_common
    GTest::GTest
    GTest::Main
)

# Add tests to CTest
add_test(NAME storage_tests COMMAND storage_tests)
add_test(NAME network_tests COMMAND network_tests)

