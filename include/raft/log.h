#pragma once

#include <vector>
#include <string>
#include <cstdint>
#include <mutex>

namespace kvstore {
namespace raft {

enum class LogEntryType : uint8_t {
    COMMAND = 1,
    NO_OP = 2,
    CONFIGURATION = 3
};

struct LogEntry {
    uint64_t term;
    uint64_t index;
    LogEntryType type;
    std::vector<uint8_t> data;
    
    LogEntry() : term(0), index(0), type(LogEntryType::COMMAND) {}
    LogEntry(uint64_t t, uint64_t i, LogEntryType ty, std::vector<uint8_t> d)
        : term(t), index(i), type(ty), data(std::move(d)) {}
};

class RaftLog {
public:
    RaftLog();
    ~RaftLog() = default;
    
    // Append entries
    bool append(const LogEntry& entry);
    bool append(const std::vector<LogEntry>& entries);
    
    // Get entries
    LogEntry get_entry(uint64_t index) const;
    std::vector<LogEntry> get_entries(uint64_t start_index, uint64_t end_index) const;
    std::vector<LogEntry> get_entries_from(uint64_t start_index) const;
    
    // Delete entries from index onwards (for log conflicts)
    void delete_from(uint64_t index);
    
    // Get log metadata
    uint64_t get_last_index() const;
    uint64_t get_last_term() const;
    uint64_t get_term(uint64_t index) const;
    size_t size() const;
    bool empty() const;
    
    // Compaction
    void compact(uint64_t through_index);
    uint64_t get_snapshot_index() const { return snapshot_index_; }
    uint64_t get_snapshot_term() const { return snapshot_term_; }

private:
    mutable std::mutex mutex_;
    std::vector<LogEntry> entries_;
    uint64_t snapshot_index_;
    uint64_t snapshot_term_;
};

} // namespace raft
} // namespace kvstore

