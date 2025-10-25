#pragma once

#include <string>
#include <vector>
#include <cstdint>

namespace kvstore {

struct NodeConfig {
    uint32_t id;
    std::string host;
    uint16_t port;
    
    NodeConfig() : id(0), port(0) {}
    NodeConfig(uint32_t id, std::string host, uint16_t port)
        : id(id), host(std::move(host)), port(port) {}
};

struct RaftConfig {
    uint32_t election_timeout_min_ms = 150;
    uint32_t election_timeout_max_ms = 300;
    uint32_t heartbeat_interval_ms = 50;
    uint32_t max_entries_per_append = 100;
    uint32_t snapshot_interval = 10000; // Apply snapshot every N entries
    
    RaftConfig() = default;
};

struct StorageConfig {
    std::string wal_dir = "./data/wal";
    std::string snapshot_dir = "./data/snapshots";
    size_t cache_size_mb = 256;
    size_t max_wal_size_mb = 1024;
    bool fsync_enabled = true;
    
    StorageConfig() = default;
};

struct NetworkConfig {
    size_t max_connections = 1000;
    size_t buffer_size = 65536;
    uint32_t connect_timeout_ms = 3000;
    uint32_t read_timeout_ms = 5000;
    uint32_t write_timeout_ms = 5000;
    
    NetworkConfig() = default;
};

class Config {
public:
    static Config& instance();
    
    bool load_from_file(const std::string& filename);
    bool load_from_args(int argc, char* argv[]);
    
    const std::vector<NodeConfig>& get_cluster_nodes() const { return cluster_nodes_; }
    const NodeConfig& get_self_node() const { return self_node_; }
    const RaftConfig& get_raft_config() const { return raft_config_; }
    const StorageConfig& get_storage_config() const { return storage_config_; }
    const NetworkConfig& get_network_config() const { return network_config_; }
    
    void set_self_node(const NodeConfig& node) { self_node_ = node; }
    void add_cluster_node(const NodeConfig& node) { cluster_nodes_.push_back(node); }
    void set_raft_config(const RaftConfig& config) { raft_config_ = config; }
    void set_storage_config(const StorageConfig& config) { storage_config_ = config; }
    void set_network_config(const NetworkConfig& config) { network_config_ = config; }

private:
    Config() = default;
    Config(const Config&) = delete;
    Config& operator=(const Config&) = delete;
    
    NodeConfig self_node_;
    std::vector<NodeConfig> cluster_nodes_;
    RaftConfig raft_config_;
    StorageConfig storage_config_;
    NetworkConfig network_config_;
};

} // namespace kvstore

