#pragma once

#include <string>
#include <vector>
#include <memory>
#include <mutex>
#include <optional>
#include <atomic>

namespace kvstore {
namespace storage {

class HashTable {
public:
    explicit HashTable(size_t num_buckets = 1024);
    ~HashTable() = default;
    
    // Basic operations
    bool put(const std::string& key, const std::string& value);
    std::optional<std::string> get(const std::string& key);
    bool del(const std::string& key);
    bool exists(const std::string& key);
    
    // Batch operations
    std::vector<std::string> get_all_keys();
    size_t size() const;
    void clear();
    
    // Snapshot support
    std::vector<std::pair<std::string, std::string>> get_all_entries();

private:
    struct Entry {
        std::string key;
        std::string value;
        std::unique_ptr<Entry> next;
        
        Entry(std::string k, std::string v)
            : key(std::move(k)), value(std::move(v)), next(nullptr) {}
    };
    
    struct Bucket {
        std::unique_ptr<Entry> head;
        mutable std::mutex mutex;
        
        Bucket() = default;
    };
    
    size_t hash(const std::string& key) const;
    
    std::vector<std::unique_ptr<Bucket>> buckets_;
    size_t num_buckets_;
    std::atomic<size_t> size_;
};

} // namespace storage
} // namespace kvstore

