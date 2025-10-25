#include "raft/log.h"
#include "common/logger.h"

namespace kvstore {
namespace raft {

RaftLog::RaftLog() : snapshot_index_(0), snapshot_term_(0) {}

bool RaftLog::append(const LogEntry& entry) {
    std::lock_guard<std::mutex> lock(mutex_);
    entries_.push_back(entry);
    return true;
}

bool RaftLog::append(const std::vector<LogEntry>& entries) {
    std::lock_guard<std::mutex> lock(mutex_);
    entries_.insert(entries_.end(), entries.begin(), entries.end());
    return true;
}

LogEntry RaftLog::get_entry(uint64_t index) const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (index <= snapshot_index_) {
        LOG_WARNING("Requested entry at index ", index, " which is in snapshot");
        return LogEntry();
    }
    
    uint64_t array_index = index - snapshot_index_ - 1;
    if (array_index >= entries_.size()) {
        return LogEntry();
    }
    
    return entries_[array_index];
}

std::vector<LogEntry> RaftLog::get_entries(uint64_t start_index, uint64_t end_index) const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    std::vector<LogEntry> result;
    
    if (start_index <= snapshot_index_ || start_index > end_index) {
        return result;
    }
    
    uint64_t start_array_idx = start_index - snapshot_index_ - 1;
    uint64_t end_array_idx = end_index - snapshot_index_ - 1;
    
    end_array_idx = std::min(end_array_idx, static_cast<uint64_t>(entries_.size()) - 1);
    
    for (uint64_t i = start_array_idx; i <= end_array_idx && i < entries_.size(); i++) {
        result.push_back(entries_[i]);
    }
    
    return result;
}

std::vector<LogEntry> RaftLog::get_entries_from(uint64_t start_index) const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    std::vector<LogEntry> result;
    
    if (start_index <= snapshot_index_) {
        return result;
    }
    
    uint64_t start_array_idx = start_index - snapshot_index_ - 1;
    
    for (uint64_t i = start_array_idx; i < entries_.size(); i++) {
        result.push_back(entries_[i]);
    }
    
    return result;
}

void RaftLog::delete_from(uint64_t index) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (index <= snapshot_index_) {
        LOG_WARNING("Cannot delete entries at or before snapshot index ", snapshot_index_);
        return;
    }
    
    uint64_t array_index = index - snapshot_index_ - 1;
    
    if (array_index < entries_.size()) {
        entries_.erase(entries_.begin() + array_index, entries_.end());
        LOG_DEBUG("Deleted log entries from index ", index);
    }
}

uint64_t RaftLog::get_last_index() const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (entries_.empty()) {
        return snapshot_index_;
    }
    
    return entries_.back().index;
}

uint64_t RaftLog::get_last_term() const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (entries_.empty()) {
        return snapshot_term_;
    }
    
    return entries_.back().term;
}

uint64_t RaftLog::get_term(uint64_t index) const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (index == snapshot_index_) {
        return snapshot_term_;
    }
    
    if (index < snapshot_index_) {
        return 0;
    }
    
    uint64_t array_index = index - snapshot_index_ - 1;
    
    if (array_index >= entries_.size()) {
        return 0;
    }
    
    return entries_[array_index].term;
}

size_t RaftLog::size() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return entries_.size();
}

bool RaftLog::empty() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return entries_.empty();
}

void RaftLog::compact(uint64_t through_index) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (through_index <= snapshot_index_) {
        return;
    }
    
    uint64_t array_index = through_index - snapshot_index_ - 1;
    
    if (array_index >= entries_.size()) {
        return;
    }
    
    snapshot_term_ = entries_[array_index].term;
    snapshot_index_ = through_index;
    
    entries_.erase(entries_.begin(), entries_.begin() + array_index + 1);
    
    LOG_INFO("Compacted log through index ", through_index);
}

} // namespace raft
} // namespace kvstore

