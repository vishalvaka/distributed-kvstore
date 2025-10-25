#include "storage/snapshot.h"
#include "common/logger.h"
#include "common/utils.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>

namespace kvstore {
namespace storage {

SnapshotManager::SnapshotManager(const std::string& directory)
    : directory_(directory) {
    if (!utils::file_exists(directory_)) {
        utils::create_directory(directory_);
    }
}

bool SnapshotManager::create_snapshot(
    const std::unordered_map<std::string, std::string>& data,
    uint64_t last_index,
    uint64_t last_term) {
    
    std::string filename = get_snapshot_filename(last_index);
    std::ofstream output(filename, std::ios::binary);
    
    if (!output.is_open()) {
        LOG_ERROR("Failed to create snapshot file: ", filename);
        return false;
    }
    
    // Write metadata
    uint64_t timestamp = utils::current_time_ms();
    size_t entry_count = data.size();
    
    output.write(reinterpret_cast<const char*>(&last_index), sizeof(last_index));
    output.write(reinterpret_cast<const char*>(&last_term), sizeof(last_term));
    output.write(reinterpret_cast<const char*>(&timestamp), sizeof(timestamp));
    output.write(reinterpret_cast<const char*>(&entry_count), sizeof(entry_count));
    
    // Write data entries
    for (const auto& [key, value] : data) {
        uint32_t key_len = key.size();
        uint32_t value_len = value.size();
        
        output.write(reinterpret_cast<const char*>(&key_len), sizeof(key_len));
        output.write(key.data(), key_len);
        output.write(reinterpret_cast<const char*>(&value_len), sizeof(value_len));
        output.write(value.data(), value_len);
    }
    
    output.close();
    
    LOG_INFO("Created snapshot with ", entry_count, " entries at index ", last_index);
    return true;
}

bool SnapshotManager::load_snapshot(
    std::unordered_map<std::string, std::string>& data,
    SnapshotMetadata& metadata) {
    
    std::string filename = get_latest_snapshot_path();
    if (filename.empty()) {
        LOG_INFO("No snapshot found");
        return false;
    }
    
    std::ifstream input(filename, std::ios::binary);
    if (!input.is_open()) {
        LOG_ERROR("Failed to open snapshot file: ", filename);
        return false;
    }
    
    // Read metadata
    input.read(reinterpret_cast<char*>(&metadata.last_included_index), 
              sizeof(metadata.last_included_index));
    input.read(reinterpret_cast<char*>(&metadata.last_included_term), 
              sizeof(metadata.last_included_term));
    input.read(reinterpret_cast<char*>(&metadata.timestamp), 
              sizeof(metadata.timestamp));
    input.read(reinterpret_cast<char*>(&metadata.entry_count), 
              sizeof(metadata.entry_count));
    
    // Read data entries
    data.clear();
    for (size_t i = 0; i < metadata.entry_count; i++) {
        uint32_t key_len, value_len;
        
        input.read(reinterpret_cast<char*>(&key_len), sizeof(key_len));
        std::string key(key_len, '\0');
        input.read(&key[0], key_len);
        
        input.read(reinterpret_cast<char*>(&value_len), sizeof(value_len));
        std::string value(value_len, '\0');
        input.read(&value[0], value_len);
        
        if (input.good()) {
            data[key] = value;
        }
    }
    
    input.close();
    
    LOG_INFO("Loaded snapshot with ", data.size(), " entries from index ", 
             metadata.last_included_index);
    return true;
}

SnapshotMetadata SnapshotManager::get_latest_metadata() {
    SnapshotMetadata metadata;
    std::string filename = get_latest_snapshot_path();
    
    if (filename.empty()) {
        return metadata;
    }
    
    std::ifstream input(filename, std::ios::binary);
    if (!input.is_open()) {
        return metadata;
    }
    
    input.read(reinterpret_cast<char*>(&metadata.last_included_index), 
              sizeof(metadata.last_included_index));
    input.read(reinterpret_cast<char*>(&metadata.last_included_term), 
              sizeof(metadata.last_included_term));
    input.read(reinterpret_cast<char*>(&metadata.timestamp), 
              sizeof(metadata.timestamp));
    input.read(reinterpret_cast<char*>(&metadata.entry_count), 
              sizeof(metadata.entry_count));
    
    input.close();
    return metadata;
}

std::vector<std::string> SnapshotManager::list_snapshots() {
    auto files = utils::list_directory(directory_);
    std::vector<std::string> snapshots;
    
    for (const auto& file : files) {
        if (file.find("snapshot_") == 0) {
            snapshots.push_back(directory_ + "/" + file);
        }
    }
    
    std::sort(snapshots.begin(), snapshots.end());
    return snapshots;
}

bool SnapshotManager::cleanup_old_snapshots(size_t keep_count) {
    auto snapshots = list_snapshots();
    
    if (snapshots.size() <= keep_count) {
        return true;
    }
    
    // Keep only the latest snapshots
    size_t to_delete = snapshots.size() - keep_count;
    for (size_t i = 0; i < to_delete; i++) {
        if (utils::delete_file(snapshots[i])) {
            LOG_INFO("Deleted old snapshot: ", snapshots[i]);
        }
    }
    
    return true;
}

std::string SnapshotManager::get_snapshot_filename(uint64_t index) const {
    std::ostringstream oss;
    oss << directory_ << "/snapshot_" << std::setfill('0') << std::setw(12) 
        << index << ".snap";
    return oss.str();
}

std::string SnapshotManager::get_latest_snapshot_path() {
    auto snapshots = list_snapshots();
    if (snapshots.empty()) {
        return "";
    }
    return snapshots.back();
}

} // namespace storage
} // namespace kvstore

