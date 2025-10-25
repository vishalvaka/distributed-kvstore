#pragma once

#include "raft/log.h"
#include <vector>
#include <cstdint>

namespace kvstore {
namespace raft {

// Request Vote RPC
struct RequestVoteRequest {
    uint64_t term;
    uint64_t candidate_id;
    uint64_t last_log_index;
    uint64_t last_log_term;
};

struct RequestVoteResponse {
    uint64_t term;
    bool vote_granted;
};

// Append Entries RPC
struct AppendEntriesRequest {
    uint64_t term;
    uint64_t leader_id;
    uint64_t prev_log_index;
    uint64_t prev_log_term;
    std::vector<LogEntry> entries;
    uint64_t leader_commit;
};

struct AppendEntriesResponse {
    uint64_t term;
    bool success;
    uint64_t match_index;  // For optimized conflict resolution
};

// Install Snapshot RPC
struct InstallSnapshotRequest {
    uint64_t term;
    uint64_t leader_id;
    uint64_t last_included_index;
    uint64_t last_included_term;
    std::vector<uint8_t> data;
};

struct InstallSnapshotResponse {
    uint64_t term;
};

} // namespace raft
} // namespace kvstore

