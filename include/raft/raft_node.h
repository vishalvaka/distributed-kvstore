#pragma once

#include "raft/log.h"
#include "raft/state_machine.h"
#include "raft/rpc.h"
#include "network/server.h"
#include "network/client.h"
#include "common/config.h"
#include <memory>
#include <string>
#include <vector>
#include <unordered_map>
#include <atomic>
#include <mutex>
#include <condition_variable>
#include <thread>
#include <functional>

namespace kvstore {
namespace raft {

enum class NodeState {
    FOLLOWER,
    CANDIDATE,
    LEADER
};

class RaftNode {
public:
    explicit RaftNode(uint32_t node_id, const std::string& data_dir);
    ~RaftNode();
    
    // Start/stop the Raft node
    bool start();
    void stop();
    bool is_running() const { return running_.load(); }
    
    // Client operations (redirects to leader if not leader)
    std::string client_request(const std::vector<uint8_t>& command);
    
    // Add peer nodes
    void add_peer(uint32_t peer_id, const std::string& host, uint16_t port);
    
    // State queries
    bool is_leader() const { return state_ == NodeState::LEADER; }
    uint32_t get_leader_id() const { return leader_id_; }
    NodeState get_state() const { return state_; }
    uint64_t get_current_term() const { return current_term_; }

private:
    // Raft RPC handlers
    RequestVoteResponse handle_request_vote(const RequestVoteRequest& request);
    AppendEntriesResponse handle_append_entries(const AppendEntriesRequest& request);
    InstallSnapshotResponse handle_install_snapshot(const InstallSnapshotRequest& request);
    
    // State transitions
    void become_follower(uint64_t term);
    void become_candidate();
    void become_leader();
    
    // Background threads
    void election_timer_thread();
    void heartbeat_thread();
    
    // Election logic
    void start_election();
    bool send_request_vote(uint32_t peer_id);
    
    // Replication logic
    void replicate_log();
    bool send_append_entries(uint32_t peer_id);
    void advance_commit_index();
    void apply_committed_entries();
    
    // Persistence
    void persist_state();
    void load_state();
    
    // Node identity
    uint32_t node_id_;
    std::string data_dir_;
    
    // Raft state
    std::atomic<NodeState> state_;
    std::atomic<uint64_t> current_term_;
    std::atomic<uint32_t> voted_for_;
    std::atomic<uint32_t> leader_id_;
    
    // Log and state machine
    std::unique_ptr<RaftLog> log_;
    std::unique_ptr<StateMachine> state_machine_;
    
    // Volatile state
    uint64_t commit_index_;
    uint64_t last_applied_;
    
    // Leader state
    std::unordered_map<uint32_t, uint64_t> next_index_;
    std::unordered_map<uint32_t, uint64_t> match_index_;
    
    // Peers
    struct PeerInfo {
        uint32_t id;
        std::string host;
        uint16_t port;
        std::unique_ptr<network::Client> client;
    };
    std::unordered_map<uint32_t, PeerInfo> peers_;
    
    // Networking
    std::unique_ptr<network::Server> server_;
    
    // Threading
    std::atomic<bool> running_;
    std::unique_ptr<std::thread> election_thread_;
    std::unique_ptr<std::thread> heartbeat_thread_;
    std::mutex mutex_;
    std::condition_variable election_cv_;
    uint64_t last_heartbeat_time_;
    
    // Configuration
    uint32_t election_timeout_ms_;
    uint32_t heartbeat_interval_ms_;
};

} // namespace raft
} // namespace kvstore

