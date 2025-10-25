#include "raft/state_machine.h"
#include "common/logger.h"
#include "common/utils.h"
#include <cstring>

namespace kvstore {
namespace raft {

StateMachine::StateMachine(const std::string& data_dir)
    : data_dir_(data_dir) {
    
    store_ = std::make_unique<storage::HashTable>();
    wal_ = std::make_unique<storage::WriteAheadLog>(data_dir + "/wal");
    snapshot_manager_ = std::make_unique<storage::SnapshotManager>(data_dir + "/snapshots");
    
    // Try to load from snapshot first
    if (!load_snapshot()) {
        // If no snapshot, replay from WAL
        auto entries = wal_->read_all();
        for (const auto& entry : entries) {
            if (entry.type == storage::WALEntryType::PUT) {
                store_->put(entry.key, entry.value);
            } else if (entry.type == storage::WALEntryType::DELETE) {
                store_->del(entry.key);
            }
        }
    }
}

std::string StateMachine::apply(const std::vector<uint8_t>& command) {
    auto cmd = decode_command(command);
    
    switch (cmd.type) {
        case CommandType::PUT: {
            store_->put(cmd.key, cmd.value);
            
            // Write to WAL
            storage::WALEntry wal_entry(
                storage::WALEntryType::PUT,
                cmd.key,
                cmd.value,
                utils::current_time_ms(),
                0
            );
            wal_->append(wal_entry);
            
            return "OK";
        }
        
        case CommandType::GET: {
            auto value = store_->get(cmd.key);
            if (value) {
                return *value;
            }
            return "";
        }
        
        case CommandType::DELETE: {
            bool deleted = store_->del(cmd.key);
            
            if (deleted) {
                // Write to WAL
                storage::WALEntry wal_entry(
                    storage::WALEntryType::DELETE,
                    cmd.key,
                    "",
                    utils::current_time_ms(),
                    0
                );
                wal_->append(wal_entry);
            }
            
            return deleted ? "OK" : "NOT_FOUND";
        }
        
        default:
            return "ERROR: Unknown command type";
    }
}

std::vector<uint8_t> StateMachine::encode_put(const std::string& key, const std::string& value) {
    std::vector<uint8_t> data;
    
    data.push_back(static_cast<uint8_t>(CommandType::PUT));
    
    uint32_t key_len = key.size();
    const uint8_t* key_len_bytes = reinterpret_cast<const uint8_t*>(&key_len);
    data.insert(data.end(), key_len_bytes, key_len_bytes + 4);
    data.insert(data.end(), key.begin(), key.end());
    
    uint32_t value_len = value.size();
    const uint8_t* value_len_bytes = reinterpret_cast<const uint8_t*>(&value_len);
    data.insert(data.end(), value_len_bytes, value_len_bytes + 4);
    data.insert(data.end(), value.begin(), value.end());
    
    return data;
}

std::vector<uint8_t> StateMachine::encode_get(const std::string& key) {
    std::vector<uint8_t> data;
    
    data.push_back(static_cast<uint8_t>(CommandType::GET));
    
    uint32_t key_len = key.size();
    const uint8_t* key_len_bytes = reinterpret_cast<const uint8_t*>(&key_len);
    data.insert(data.end(), key_len_bytes, key_len_bytes + 4);
    data.insert(data.end(), key.begin(), key.end());
    
    return data;
}

std::vector<uint8_t> StateMachine::encode_delete(const std::string& key) {
    std::vector<uint8_t> data;
    
    data.push_back(static_cast<uint8_t>(CommandType::DELETE));
    
    uint32_t key_len = key.size();
    const uint8_t* key_len_bytes = reinterpret_cast<const uint8_t*>(&key_len);
    data.insert(data.end(), key_len_bytes, key_len_bytes + 4);
    data.insert(data.end(), key.begin(), key.end());
    
    return data;
}

bool StateMachine::create_snapshot(uint64_t index, uint64_t term) {
    auto entries = store_->get_all_entries();
    std::unordered_map<std::string, std::string> data;
    
    for (const auto& [key, value] : entries) {
        data[key] = value;
    }
    
    bool success = snapshot_manager_->create_snapshot(data, index, term);
    
    if (success) {
        // Checkpoint WAL
        wal_->checkpoint(index);
    }
    
    return success;
}

bool StateMachine::load_snapshot() {
    std::unordered_map<std::string, std::string> data;
    storage::SnapshotMetadata metadata;
    
    if (!snapshot_manager_->load_snapshot(data, metadata)) {
        return false;
    }
    
    store_->clear();
    for (const auto& [key, value] : data) {
        store_->put(key, value);
    }
    
    LOG_INFO("Loaded snapshot with ", data.size(), " entries");
    return true;
}

std::optional<std::string> StateMachine::get(const std::string& key) const {
    return store_->get(key);
}

size_t StateMachine::size() const {
    return store_->size();
}

StateMachine::Command StateMachine::decode_command(const std::vector<uint8_t>& data) {
    Command cmd;
    
    if (data.empty()) {
        return cmd;
    }
    
    size_t offset = 0;
    cmd.type = static_cast<CommandType>(data[offset++]);
    
    // Read key
    if (offset + 4 > data.size()) {
        return cmd;
    }
    
    uint32_t key_len;
    std::memcpy(&key_len, data.data() + offset, 4);
    offset += 4;
    
    if (offset + key_len > data.size()) {
        return cmd;
    }
    
    cmd.key.assign(data.begin() + offset, data.begin() + offset + key_len);
    offset += key_len;
    
    // Read value (for PUT command)
    if (cmd.type == CommandType::PUT && offset + 4 <= data.size()) {
        uint32_t value_len;
        std::memcpy(&value_len, data.data() + offset, 4);
        offset += 4;
        
        if (offset + value_len <= data.size()) {
            cmd.value.assign(data.begin() + offset, data.begin() + offset + value_len);
        }
    }
    
    return cmd;
}

} // namespace raft
} // namespace kvstore

