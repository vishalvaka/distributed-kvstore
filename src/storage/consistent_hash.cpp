#include "storage/consistent_hash.h"
#include "common/utils.h"
#include "common/logger.h"
#include <algorithm>
#include <sstream>
#include <unordered_set>

namespace kvstore {
namespace storage {

ConsistentHash::ConsistentHash(size_t virtual_nodes)
    : virtual_nodes_(virtual_nodes) {}

void ConsistentHash::add_node(const std::string& node) {
    // Check if node already exists
    if (std::find(nodes_.begin(), nodes_.end(), node) != nodes_.end()) {
        return;
    }
    
    nodes_.push_back(node);
    
    // Add virtual nodes to the ring
    for (size_t i = 0; i < virtual_nodes_; i++) {
        std::string virtual_node = get_virtual_node_name(node, i);
        uint64_t hash_value = hash(virtual_node);
        ring_[hash_value] = node;
    }
    
    LOG_INFO("Added node to consistent hash ring: ", node, 
             " (", virtual_nodes_, " virtual nodes)");
}

void ConsistentHash::remove_node(const std::string& node) {
    auto it = std::find(nodes_.begin(), nodes_.end(), node);
    if (it == nodes_.end()) {
        return;
    }
    
    nodes_.erase(it);
    
    // Remove virtual nodes from the ring
    for (size_t i = 0; i < virtual_nodes_; i++) {
        std::string virtual_node = get_virtual_node_name(node, i);
        uint64_t hash_value = hash(virtual_node);
        ring_.erase(hash_value);
    }
    
    LOG_INFO("Removed node from consistent hash ring: ", node);
}

std::string ConsistentHash::get_node(const std::string& key) const {
    if (ring_.empty()) {
        return "";
    }
    
    uint64_t hash_value = hash(key);
    
    // Find the first node with hash >= key's hash
    auto it = ring_.lower_bound(hash_value);
    
    // Wrap around if necessary
    if (it == ring_.end()) {
        it = ring_.begin();
    }
    
    return it->second;
}

std::vector<std::string> ConsistentHash::get_all_nodes() const {
    return nodes_;
}

std::vector<std::string> ConsistentHash::get_replicas(
    const std::string& key, size_t n) const {
    
    if (ring_.empty() || n == 0) {
        return {};
    }
    
    std::vector<std::string> replicas;
    std::unordered_set<std::string> seen;
    
    uint64_t hash_value = hash(key);
    auto it = ring_.lower_bound(hash_value);
    
    // Collect unique physical nodes
    while (replicas.size() < n && seen.size() < nodes_.size()) {
        if (it == ring_.end()) {
            it = ring_.begin();
        }
        
        const std::string& node = it->second;
        if (seen.find(node) == seen.end()) {
            replicas.push_back(node);
            seen.insert(node);
        }
        
        ++it;
    }
    
    return replicas;
}

uint64_t ConsistentHash::hash(const std::string& str) const {
    return utils::hash_string(str);
}

std::string ConsistentHash::get_virtual_node_name(
    const std::string& node, size_t index) const {
    std::ostringstream oss;
    oss << node << "#" << index;
    return oss.str();
}

} // namespace storage
} // namespace kvstore

