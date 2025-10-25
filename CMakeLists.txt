cmake_minimum_required(VERSION 3.15)
project(distributed-kvstore VERSION 1.0.0 LANGUAGES CXX)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Compiler flags
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -Wpedantic")
set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -g -O0 -fsanitize=address")
set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -O3 -DNDEBUG")

# Output directories
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# Include directories
include_directories(${CMAKE_SOURCE_DIR}/include)

# Find dependencies
find_package(Threads REQUIRED)
find_package(OpenSSL REQUIRED)

# Option to build tests
option(BUILD_TESTS "Build tests" ON)
option(BUILD_EXAMPLES "Build examples" ON)
option(BUILD_BENCHMARKS "Build benchmarks" ON)

# Common library
add_library(kvstore_common STATIC
    src/common/logger.cpp
    src/common/config.cpp
    src/common/utils.cpp
)
target_include_directories(kvstore_common PUBLIC include)
target_link_libraries(kvstore_common PUBLIC Threads::Threads)

# Network library
add_library(kvstore_network STATIC
    src/network/epoll_event_loop.cpp
    src/network/tcp_connection.cpp
    src/network/protocol.cpp
    src/network/server.cpp
    src/network/client.cpp
)
target_include_directories(kvstore_network PUBLIC include)
target_link_libraries(kvstore_network PUBLIC kvstore_common Threads::Threads)

# Raft library
add_library(kvstore_raft STATIC
    src/raft/raft_node.cpp
    src/raft/log.cpp
    src/raft/state_machine.cpp
    src/raft/rpc.cpp
)
target_include_directories(kvstore_raft PUBLIC include)
target_link_libraries(kvstore_raft PUBLIC kvstore_common kvstore_network)

# Storage library
add_library(kvstore_storage STATIC
    src/storage/hash_table.cpp
    src/storage/lru_cache.cpp
    src/storage/wal.cpp
    src/storage/snapshot.cpp
    src/storage/consistent_hash.cpp
)
target_include_directories(kvstore_storage PUBLIC include)
target_link_libraries(kvstore_storage PUBLIC kvstore_common)

# Cache library
add_library(kvstore_cache STATIC
    src/cache/lru_cache.cpp
    src/cache/cache_manager.cpp
)
target_include_directories(kvstore_cache PUBLIC include)
target_link_libraries(kvstore_cache PUBLIC kvstore_common)

# Main server executable
add_executable(kvstore_server
    src/main/server_main.cpp
)
target_link_libraries(kvstore_server
    kvstore_raft
    kvstore_network
    kvstore_storage
    kvstore_cache
    kvstore_common
)

# Client CLI executable
add_executable(kvstore_cli
    src/main/cli_main.cpp
)
target_link_libraries(kvstore_cli
    kvstore_network
    kvstore_common
)

# Install targets
install(TARGETS kvstore_server kvstore_cli
    RUNTIME DESTINATION bin
)

install(DIRECTORY include/
    DESTINATION include
    FILES_MATCHING PATTERN "*.h"
)

# Tests
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# Examples
if(BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

# Print build configuration
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "C++ compiler: ${CMAKE_CXX_COMPILER}")
message(STATUS "C++ flags: ${CMAKE_CXX_FLAGS}")

