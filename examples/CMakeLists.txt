cmake_minimum_required(VERSION 3.15)

# Simple client example
add_executable(simple_client
    simple_client.cpp
)
target_link_libraries(simple_client
    kvstore_network
    kvstore_common
)

# Performance benchmark
add_executable(benchmark
    benchmark.cpp
)
target_link_libraries(benchmark
    kvstore_network
    kvstore_storage
    kvstore_common
)

# Multi-threaded client example
add_executable(multi_client
    multi_client.cpp
)
target_link_libraries(multi_client
    kvstore_network
    kvstore_common
    Threads::Threads
)

