#pragma once

#include "storage/hash_table.h"
#include "storage/wal.h"
#include "storage/snapshot.h"
#include <memory>
#include <string>
#include <vector>
#include <cstdint>

namespace kvstore {
namespace raft {

class StateMachine {
public:
    explicit StateMachine(const std::string& data_dir);
    ~StateMachine() = default;
    
    // Apply command to state machine
    std::string apply(const std::vector<uint8_t>& command);
    
    // KV operations (for building commands)
    static std::vector<uint8_t> encode_put(const std::string& key, const std::string& value);
    static std::vector<uint8_t> encode_get(const std::string& key);
    static std::vector<uint8_t> encode_delete(const std::string& key);
    
    // Snapshot support
    bool create_snapshot(uint64_t index, uint64_t term);
    bool load_snapshot();
    
    // Direct access for queries (read-only)
    std::optional<std::string> get(const std::string& key) const;
    size_t size() const;

private:
    enum class CommandType : uint8_t {
        PUT = 1,
        GET = 2,
        DELETE = 3
    };
    
    struct Command {
        CommandType type;
        std::string key;
        std::string value;
    };
    
    Command decode_command(const std::vector<uint8_t>& data);
    
    std::unique_ptr<storage::HashTable> store_;
    std::unique_ptr<storage::WriteAheadLog> wal_;
    std::unique_ptr<storage::SnapshotManager> snapshot_manager_;
    std::string data_dir_;
};

} // namespace raft
} // namespace kvstore

