#include "storage/lru_cache.h"

namespace kvstore {
namespace storage {

LRUCache::LRUCache(size_t capacity)
    : capacity_(capacity), hit_count_(0), miss_count_(0) {}

bool LRUCache::put(const std::string& key, const std::string& value) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    auto it = cache_map_.find(key);
    if (it != cache_map_.end()) {
        // Update existing entry
        it->second->value = value;
        move_to_front(it->second);
        return true;
    }
    
    // Add new entry
    if (cache_list_.size() >= capacity_) {
        evict_lru();
    }
    
    cache_list_.emplace_front(key, value);
    cache_map_[key] = cache_list_.begin();
    
    return true;
}

std::optional<std::string> LRUCache::get(const std::string& key) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    auto it = cache_map_.find(key);
    if (it == cache_map_.end()) {
        miss_count_++;
        return std::nullopt;
    }
    
    hit_count_++;
    move_to_front(it->second);
    return it->second->value;
}

bool LRUCache::del(const std::string& key) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    auto it = cache_map_.find(key);
    if (it == cache_map_.end()) {
        return false;
    }
    
    cache_list_.erase(it->second);
    cache_map_.erase(it);
    return true;
}

bool LRUCache::exists(const std::string& key) {
    std::lock_guard<std::mutex> lock(mutex_);
    return cache_map_.find(key) != cache_map_.end();
}

size_t LRUCache::size() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return cache_list_.size();
}

void LRUCache::clear() {
    std::lock_guard<std::mutex> lock(mutex_);
    cache_list_.clear();
    cache_map_.clear();
    hit_count_ = 0;
    miss_count_ = 0;
}

double LRUCache::get_hit_ratio() const {
    uint64_t total = hit_count_ + miss_count_;
    if (total == 0) {
        return 0.0;
    }
    return static_cast<double>(hit_count_) / total;
}

void LRUCache::evict_lru() {
    if (cache_list_.empty()) {
        return;
    }
    
    const std::string& key = cache_list_.back().key;
    cache_map_.erase(key);
    cache_list_.pop_back();
}

void LRUCache::move_to_front(CacheList::iterator it) {
    if (it == cache_list_.begin()) {
        return;
    }
    
    cache_list_.splice(cache_list_.begin(), cache_list_, it);
}

} // namespace storage
} // namespace kvstore

