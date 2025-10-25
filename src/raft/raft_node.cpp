#include "raft/raft_node.h"
#include "common/logger.h"
#include "common/utils.h"
#include <algorithm>

namespace kvstore {
namespace raft {

RaftNode::RaftNode(uint32_t node_id, const std::string& data_dir)
    : node_id_(node_id),
      data_dir_(data_dir),
      state_(NodeState::FOLLOWER),
      current_term_(0),
      voted_for_(0),
      leader_id_(0),
      commit_index_(0),
      last_applied_(0),
      running_(false),
      last_heartbeat_time_(0),
      election_timeout_ms_(utils::random_range(150, 300)),
      heartbeat_interval_ms_(50) {
    
    log_ = std::make_unique<RaftLog>();
    state_machine_ = std::make_unique<StateMachine>(data_dir);
    
    load_state();
}

RaftNode::~RaftNode() {
    stop();
}

bool RaftNode::start() {
    if (running_.exchange(true)) {
        return false;
    }
    
    // Start election timer thread
    election_thread_ = std::make_unique<std::thread>([this]() {
        election_timer_thread();
    });
    
    // Start heartbeat thread (for leader)
    heartbeat_thread_ = std::make_unique<std::thread>([this]() {
        heartbeat_thread();
    });
    
    last_heartbeat_time_ = utils::current_time_ms();
    
    LOG_INFO("Raft node ", node_id_, " started");
    return true;
}

void RaftNode::stop() {
    running_.store(false);
    election_cv_.notify_all();
    
    if (election_thread_ && election_thread_->joinable()) {
        election_thread_->join();
    }
    
    if (heartbeat_thread_ && heartbeat_thread_->joinable()) {
        heartbeat_thread_->join();
    }
    
    LOG_INFO("Raft node ", node_id_, " stopped");
}

void RaftNode::add_peer(uint32_t peer_id, const std::string& host, uint16_t port) {
    PeerInfo peer;
    peer.id = peer_id;
    peer.host = host;
    peer.port = port;
    peer.client = std::make_unique<network::Client>(host, port);
    
    peers_[peer_id] = std::move(peer);
    
    LOG_INFO("Added peer: ", peer_id, " at ", host, ":", port);
}

std::string RaftNode::client_request(const std::vector<uint8_t>& command) {
    if (state_ != NodeState::LEADER) {
        return "ERROR: Not leader, leader is node " + std::to_string(leader_id_);
    }
    
    std::lock_guard<std::mutex> lock(mutex_);
    
    // Append to log
    LogEntry entry(current_term_, log_->get_last_index() + 1, LogEntryType::COMMAND, command);
    log_->append(entry);
    
    persist_state();
    
    // Replicate to followers
    replicate_log();
    
    // Wait for commit (simplified - in production, use callbacks)
    // For now, return immediately
    return "PENDING";
}

void RaftNode::election_timer_thread() {
    while (running_.load()) {
        std::unique_lock<std::mutex> lock(mutex_);
        
        uint64_t elapsed = utils::current_time_ms() - last_heartbeat_time_;
        
        if (state_ != NodeState::LEADER && elapsed >= election_timeout_ms_) {
            LOG_INFO("Election timeout, starting election");
            start_election();
            last_heartbeat_time_ = utils::current_time_ms();
            election_timeout_ms_ = utils::random_range(150, 300);
        }
        
        lock.unlock();
        
        // Sleep for a bit
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}

void RaftNode::heartbeat_thread() {
    while (running_.load()) {
        if (state_ == NodeState::LEADER) {
            replicate_log();
        }
        
        std::this_thread::sleep_for(std::chrono::milliseconds(heartbeat_interval_ms_));
    }
}

void RaftNode::start_election() {
    become_candidate();
    
    uint32_t votes = 1; // Vote for self
    uint32_t needed_votes = (peers_.size() + 1) / 2 + 1;
    
    LOG_INFO("Node ", node_id_, " starting election for term ", current_term_);
    
    // Request votes from all peers
    for (auto& [peer_id, peer] : peers_) {
        if (send_request_vote(peer_id)) {
            votes++;
        }
    }
    
    if (votes >= needed_votes) {
        LOG_INFO("Node ", node_id_, " won election with ", votes, " votes");
        become_leader();
    } else {
        LOG_INFO("Node ", node_id_, " lost election with ", votes, " votes");
    }
}

bool RaftNode::send_request_vote(uint32_t peer_id) {
    auto it = peers_.find(peer_id);
    if (it == peers_.end()) {
        return false;
    }
    
    auto& peer = it->second;
    
    // Connect if not connected
    if (!peer.client->is_connected()) {
        if (!peer.client->connect()) {
            LOG_WARNING("Failed to connect to peer ", peer_id);
            return false;
        }
    }
    
    // Send RequestVote RPC (simplified - using network protocol)
    // In production, serialize RPC properly
    RequestVoteRequest request;
    request.term = current_term_;
    request.candidate_id = node_id_;
    request.last_log_index = log_->get_last_index();
    request.last_log_term = log_->get_last_term();
    
    // For now, return false (network integration needed)
    return false;
}

void RaftNode::replicate_log() {
    if (state_ != NodeState::LEADER) {
        return;
    }
    
    for (auto& [peer_id, peer] : peers_) {
        send_append_entries(peer_id);
    }
    
    advance_commit_index();
    apply_committed_entries();
}

bool RaftNode::send_append_entries(uint32_t peer_id) {
    auto it = peers_.find(peer_id);
    if (it == peers_.end()) {
        return false;
    }
    
    auto& peer = it->second;
    
    if (!peer.client->is_connected()) {
        if (!peer.client->connect()) {
            return false;
        }
    }
    
    uint64_t next_idx = next_index_[peer_id];
    if (next_idx == 0) {
        next_idx = log_->get_last_index() + 1;
        next_index_[peer_id] = next_idx;
    }
    
    // Send AppendEntries RPC
    AppendEntriesRequest request;
    request.term = current_term_;
    request.leader_id = node_id_;
    request.prev_log_index = next_idx - 1;
    request.prev_log_term = log_->get_term(next_idx - 1);
    request.entries = log_->get_entries_from(next_idx);
    request.leader_commit = commit_index_;
    
    // Network integration needed
    return false;
}

void RaftNode::advance_commit_index() {
    if (state_ != NodeState::LEADER) {
        return;
    }
    
    // Find the highest index replicated on a majority
    uint64_t last_log_index = log_->get_last_index();
    
    for (uint64_t n = commit_index_ + 1; n <= last_log_index; n++) {
        if (log_->get_term(n) != current_term_) {
            continue;
        }
        
        uint32_t replicas = 1; // Leader has it
        for (const auto& [peer_id, match_idx] : match_index_) {
            if (match_idx >= n) {
                replicas++;
            }
        }
        
        uint32_t majority = (peers_.size() + 1) / 2 + 1;
        if (replicas >= majority) {
            commit_index_ = n;
        }
    }
}

void RaftNode::apply_committed_entries() {
    while (last_applied_ < commit_index_) {
        last_applied_++;
        
        LogEntry entry = log_->get_entry(last_applied_);
        if (entry.type == LogEntryType::COMMAND) {
            std::string result = state_machine_->apply(entry.data);
            LOG_DEBUG("Applied entry ", last_applied_, ": ", result);
        }
    }
}

void RaftNode::become_follower(uint64_t term) {
    LOG_INFO("Node ", node_id_, " becoming follower for term ", term);
    
    state_ = NodeState::FOLLOWER;
    current_term_ = term;
    voted_for_ = 0;
    leader_id_ = 0;
    
    persist_state();
}

void RaftNode::become_candidate() {
    LOG_INFO("Node ", node_id_, " becoming candidate");
    
    state_ = NodeState::CANDIDATE;
    current_term_++;
    voted_for_ = node_id_;
    leader_id_ = 0;
    
    persist_state();
}

void RaftNode::become_leader() {
    LOG_INFO("Node ", node_id_, " becoming leader for term ", current_term_);
    
    state_ = NodeState::LEADER;
    leader_id_ = node_id_;
    
    // Initialize leader state
    uint64_t last_log_index = log_->get_last_index();
    for (const auto& [peer_id, _] : peers_) {
        next_index_[peer_id] = last_log_index + 1;
        match_index_[peer_id] = 0;
    }
    
    // Append no-op entry to commit entries from previous terms
    LogEntry noop(current_term_, log_->get_last_index() + 1, LogEntryType::NO_OP, {});
    log_->append(noop);
    
    persist_state();
}

RequestVoteResponse RaftNode::handle_request_vote(const RequestVoteRequest& request) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    RequestVoteResponse response;
    response.term = current_term_;
    response.vote_granted = false;
    
    // Reply false if term < currentTerm
    if (request.term < current_term_) {
        return response;
    }
    
    // If term > currentTerm, become follower
    if (request.term > current_term_) {
        become_follower(request.term);
    }
    
    // Check if we can vote for this candidate
    bool can_vote = (voted_for_ == 0 || voted_for_ == request.candidate_id);
    
    // Check if candidate's log is at least as up-to-date as ours
    uint64_t our_last_term = log_->get_last_term();
    uint64_t our_last_index = log_->get_last_index();
    
    bool log_ok = (request.last_log_term > our_last_term) ||
                  (request.last_log_term == our_last_term && 
                   request.last_log_index >= our_last_index);
    
    if (can_vote && log_ok) {
        voted_for_ = request.candidate_id;
        response.vote_granted = true;
        last_heartbeat_time_ = utils::current_time_ms();
        persist_state();
        
        LOG_INFO("Voted for candidate ", request.candidate_id, " in term ", request.term);
    }
    
    response.term = current_term_;
    return response;
}

AppendEntriesResponse RaftNode::handle_append_entries(const AppendEntriesRequest& request) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    AppendEntriesResponse response;
    response.term = current_term_;
    response.success = false;
    response.match_index = 0;
    
    // Reply false if term < currentTerm
    if (request.term < current_term_) {
        return response;
    }
    
    // If term >= currentTerm, become follower
    if (request.term >= current_term_) {
        become_follower(request.term);
        leader_id_ = request.leader_id;
    }
    
    // Reset election timer
    last_heartbeat_time_ = utils::current_time_ms();
    
    // Reply false if log doesn't contain entry at prevLogIndex with prevLogTerm
    if (request.prev_log_index > 0) {
        uint64_t prev_term = log_->get_term(request.prev_log_index);
        if (prev_term != request.prev_log_term) {
            return response;
        }
    }
    
    // If an existing entry conflicts, delete it and all that follow
    for (const auto& entry : request.entries) {
        uint64_t existing_term = log_->get_term(entry.index);
        if (existing_term != 0 && existing_term != entry.term) {
            log_->delete_from(entry.index);
        }
        
        // Append new entries
        if (log_->get_term(entry.index) == 0) {
            log_->append(entry);
        }
    }
    
    // Update commit index
    if (request.leader_commit > commit_index_) {
        commit_index_ = std::min(request.leader_commit, log_->get_last_index());
        apply_committed_entries();
    }
    
    response.success = true;
    response.match_index = log_->get_last_index();
    
    persist_state();
    
    return response;
}

InstallSnapshotResponse RaftNode::handle_install_snapshot(const InstallSnapshotRequest& request) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    InstallSnapshotResponse response;
    response.term = current_term_;
    
    if (request.term < current_term_) {
        return response;
    }
    
    if (request.term >= current_term_) {
        become_follower(request.term);
        leader_id_ = request.leader_id;
    }
    
    last_heartbeat_time_ = utils::current_time_ms();
    
    // Install snapshot (simplified)
    LOG_INFO("Installing snapshot up to index ", request.last_included_index);
    
    return response;
}

void RaftNode::persist_state() {
    // Save current term, voted_for, and log to disk
    // Simplified implementation
}

void RaftNode::load_state() {
    // Load persisted state from disk
    // Simplified implementation
}

} // namespace raft
} // namespace kvstore

