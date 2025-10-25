#pragma once

#include <string>
#include <map>
#include <vector>
#include <cstdint>
#include <functional>

namespace kvstore {
namespace storage {

class ConsistentHash {
public:
    explicit ConsistentHash(size_t virtual_nodes = 150);
    ~ConsistentHash() = default;
    
    // Add/remove nodes
    void add_node(const std::string& node);
    void remove_node(const std::string& node);
    
    // Get the node responsible for a key
    std::string get_node(const std::string& key) const;
    
    // Get all nodes
    std::vector<std::string> get_all_nodes() const;
    
    // Get N replicas for a key
    std::vector<std::string> get_replicas(const std::string& key, size_t n) const;
    
    // Statistics
    size_t node_count() const { return nodes_.size(); }
    size_t ring_size() const { return ring_.size(); }

private:
    uint64_t hash(const std::string& str) const;
    std::string get_virtual_node_name(const std::string& node, size_t index) const;
    
    size_t virtual_nodes_;
    std::map<uint64_t, std::string> ring_;  // Hash -> Node
    std::vector<std::string> nodes_;        // Physical nodes
};

} // namespace storage
} // namespace kvstore

