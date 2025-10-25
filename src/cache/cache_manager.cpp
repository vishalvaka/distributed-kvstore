#include "cache/cache_manager.h"

namespace kvstore {
namespace cache {

CacheManager::CacheManager(size_t capacity)
    : cache_(std::make_unique<storage::LRUCache>(capacity)) {}

bool CacheManager::put(const std::string& key, const std::string& value) {
    return cache_->put(key, value);
}

std::optional<std::string> CacheManager::get(const std::string& key) {
    return cache_->get(key);
}

bool CacheManager::del(const std::string& key) {
    return cache_->del(key);
}

void CacheManager::invalidate(const std::string& key) {
    cache_->del(key);
}

void CacheManager::clear() {
    cache_->clear();
}

double CacheManager::get_hit_ratio() const {
    return cache_->get_hit_ratio();
}

size_t CacheManager::get_size() const {
    return cache_->size();
}

} // namespace cache
} // namespace kvstore

