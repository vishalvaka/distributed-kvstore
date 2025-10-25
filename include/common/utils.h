#pragma once

#include <string>
#include <vector>
#include <cstdint>
#include <random>
#include <chrono>

namespace kvstore {
namespace utils {

// Hash functions
uint64_t hash_string(const std::string& str);
uint64_t hash_bytes(const void* data, size_t len);

// Random number generation
uint32_t random_range(uint32_t min, uint32_t max);
uint64_t random_u64();

// Time utilities
uint64_t current_time_ms();
uint64_t current_time_us();

// String utilities
std::vector<std::string> split(const std::string& str, char delimiter);
std::string trim(const std::string& str);
std::string to_hex(const std::vector<uint8_t>& data);
std::vector<uint8_t> from_hex(const std::string& hex);

// File utilities
bool file_exists(const std::string& path);
bool create_directory(const std::string& path);
bool delete_file(const std::string& path);
std::vector<std::string> list_directory(const std::string& path);
size_t get_file_size(const std::string& path);

// Endianness conversion
uint16_t host_to_net16(uint16_t host);
uint32_t host_to_net32(uint32_t host);
uint64_t host_to_net64(uint64_t host);
uint16_t net_to_host16(uint16_t net);
uint32_t net_to_host32(uint32_t net);
uint64_t net_to_host64(uint64_t net);

} // namespace utils
} // namespace kvstore

