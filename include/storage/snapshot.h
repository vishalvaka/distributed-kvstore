#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <cstdint>

namespace kvstore {
namespace storage {

struct SnapshotMetadata {
    uint64_t last_included_index;
    uint64_t last_included_term;
    uint64_t timestamp;
    size_t entry_count;
    
    SnapshotMetadata()
        : last_included_index(0), last_included_term(0), 
          timestamp(0), entry_count(0) {}
};

class SnapshotManager {
public:
    explicit SnapshotManager(const std::string& directory);
    ~SnapshotManager() = default;
    
    // Create snapshot from current state
    bool create_snapshot(
        const std::unordered_map<std::string, std::string>& data,
        uint64_t last_index,
        uint64_t last_term);
    
    // Load snapshot
    bool load_snapshot(
        std::unordered_map<std::string, std::string>& data,
        SnapshotMetadata& metadata);
    
    // Get latest snapshot metadata
    SnapshotMetadata get_latest_metadata();
    
    // List all snapshots
    std::vector<std::string> list_snapshots();
    
    // Delete old snapshots
    bool cleanup_old_snapshots(size_t keep_count = 3);

private:
    std::string get_snapshot_filename(uint64_t index) const;
    std::string get_latest_snapshot_path();
    
    std::string directory_;
};

} // namespace storage
} // namespace kvstore

