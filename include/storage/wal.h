#pragma once

#include <string>
#include <vector>
#include <fstream>
#include <mutex>
#include <cstdint>

namespace kvstore {
namespace storage {

enum class WALEntryType : uint8_t {
    PUT = 1,
    DELETE = 2,
    CHECKPOINT = 3
};

struct WALEntry {
    WALEntryType type;
    std::string key;
    std::string value;
    uint64_t timestamp;
    uint64_t index;  // Log index for Raft
    
    WALEntry() : type(WALEntryType::PUT), timestamp(0), index(0) {}
    WALEntry(WALEntryType t, std::string k, std::string v, uint64_t ts, uint64_t idx)
        : type(t), key(std::move(k)), value(std::move(v)), timestamp(ts), index(idx) {}
};

class WriteAheadLog {
public:
    explicit WriteAheadLog(const std::string& directory);
    ~WriteAheadLog();
    
    // Append entry to WAL
    bool append(const WALEntry& entry);
    
    // Read all entries from WAL for recovery
    std::vector<WALEntry> read_all();
    
    // Checkpoint and truncate old entries
    bool checkpoint(uint64_t up_to_index);
    
    // Force sync to disk
    bool sync();
    
    // Get current log size
    size_t get_size() const { return size_; }
    
    // Close and reopen log file
    bool rotate();

private:
    bool open_log_file();
    bool write_entry(const WALEntry& entry);
    bool read_entry(WALEntry& entry);
    std::string get_log_filename() const;
    
    std::string directory_;
    std::ofstream write_stream_;
    uint64_t file_index_;
    size_t size_;
    mutable std::mutex mutex_;
};

} // namespace storage
} // namespace kvstore

