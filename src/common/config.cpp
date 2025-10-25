#include "common/config.h"
#include "common/logger.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cstring>

namespace kvstore {

Config& Config::instance() {
    static Config instance;
    return instance;
}

bool Config::load_from_file(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        LOG_ERROR("Failed to open config file: ", filename);
        return false;
    }
    
    // Simple key=value parser
    std::string line;
    while (std::getline(file, line)) {
        // Skip comments and empty lines
        line.erase(0, line.find_first_not_of(" \t"));
        if (line.empty() || line[0] == '#') {
            continue;
        }
        
        size_t eq_pos = line.find('=');
        if (eq_pos == std::string::npos) {
            continue;
        }
        
        std::string key = line.substr(0, eq_pos);
        std::string value = line.substr(eq_pos + 1);
        
        // Trim whitespace
        key.erase(0, key.find_first_not_of(" \t"));
        key.erase(key.find_last_not_of(" \t") + 1);
        value.erase(0, value.find_first_not_of(" \t"));
        value.erase(value.find_last_not_of(" \t") + 1);
        
        // Parse configuration values
        if (key == "wal_dir") {
            storage_config_.wal_dir = value;
        } else if (key == "snapshot_dir") {
            storage_config_.snapshot_dir = value;
        } else if (key == "cache_size_mb") {
            storage_config_.cache_size_mb = std::stoull(value);
        } else if (key == "election_timeout_min_ms") {
            raft_config_.election_timeout_min_ms = std::stoul(value);
        } else if (key == "election_timeout_max_ms") {
            raft_config_.election_timeout_max_ms = std::stoul(value);
        } else if (key == "heartbeat_interval_ms") {
            raft_config_.heartbeat_interval_ms = std::stoul(value);
        }
    }
    
    LOG_INFO("Configuration loaded from ", filename);
    return true;
}

bool Config::load_from_args(int argc, char* argv[]) {
    for (int i = 1; i < argc; i++) {
        if (std::strcmp(argv[i], "--node-id") == 0 && i + 1 < argc) {
            self_node_.id = std::stoul(argv[++i]);
        } else if (std::strcmp(argv[i], "--host") == 0 && i + 1 < argc) {
            self_node_.host = argv[++i];
        } else if (std::strcmp(argv[i], "--port") == 0 && i + 1 < argc) {
            self_node_.port = std::stoul(argv[++i]);
        } else if (std::strcmp(argv[i], "--config") == 0 && i + 1 < argc) {
            return load_from_file(argv[++i]);
        } else if (std::strcmp(argv[i], "--peers") == 0 && i + 1 < argc) {
            // Parse peers: "id1:host1:port1,id2:host2:port2,..."
            std::string peers_str = argv[++i];
            std::istringstream iss(peers_str);
            std::string peer;
            while (std::getline(iss, peer, ',')) {
                std::istringstream peer_iss(peer);
                std::string id_str, host, port_str;
                if (std::getline(peer_iss, id_str, ':') &&
                    std::getline(peer_iss, host, ':') &&
                    std::getline(peer_iss, port_str)) {
                    NodeConfig node(std::stoul(id_str), host, std::stoul(port_str));
                    cluster_nodes_.push_back(node);
                }
            }
        }
    }
    
    return true;
}

} // namespace kvstore

