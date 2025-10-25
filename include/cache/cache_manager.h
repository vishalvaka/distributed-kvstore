#pragma once

#include "storage/lru_cache.h"
#include <memory>
#include <string>

namespace kvstore {
namespace cache {

class CacheManager {
public:
    explicit CacheManager(size_t capacity);
    ~CacheManager() = default;
    
    bool put(const std::string& key, const std::string& value);
    std::optional<std::string> get(const std::string& key);
    bool del(const std::string& key);
    void invalidate(const std::string& key);
    void clear();
    
    // Statistics
    double get_hit_ratio() const;
    size_t get_size() const;

private:
    std::unique_ptr<storage::LRUCache> cache_;
};

} // namespace cache
} // namespace kvstore

