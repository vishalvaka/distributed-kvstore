#pragma once

#include <string>
#include <unordered_map>
#include <list>
#include <mutex>
#include <optional>

namespace kvstore {
namespace storage {

class LRUCache {
public:
    explicit LRUCache(size_t capacity);
    ~LRUCache() = default;
    
    bool put(const std::string& key, const std::string& value);
    std::optional<std::string> get(const std::string& key);
    bool del(const std::string& key);
    bool exists(const std::string& key);
    
    size_t size() const;
    size_t capacity() const { return capacity_; }
    void clear();
    
    // Statistics
    uint64_t get_hit_count() const { return hit_count_; }
    uint64_t get_miss_count() const { return miss_count_; }
    double get_hit_ratio() const;

private:
    struct CacheEntry {
        std::string key;
        std::string value;
        
        CacheEntry(std::string k, std::string v)
            : key(std::move(k)), value(std::move(v)) {}
    };
    
    using CacheList = std::list<CacheEntry>;
    using CacheMap = std::unordered_map<std::string, CacheList::iterator>;
    
    void evict_lru();
    void move_to_front(CacheList::iterator it);
    
    size_t capacity_;
    CacheList cache_list_;
    CacheMap cache_map_;
    mutable std::mutex mutex_;
    
    uint64_t hit_count_;
    uint64_t miss_count_;
};

} // namespace storage
} // namespace kvstore

