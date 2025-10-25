#include "storage/hash_table.h"
#include "common/utils.h"
#include <algorithm>

namespace kvstore {
namespace storage {

HashTable::HashTable(size_t num_buckets)
    : num_buckets_(num_buckets), size_(0) {
    buckets_.reserve(num_buckets_);
    for (size_t i = 0; i < num_buckets_; i++) {
        buckets_.push_back(std::make_unique<Bucket>());
    }
}

size_t HashTable::hash(const std::string& key) const {
    return utils::hash_string(key) % num_buckets_;
}

bool HashTable::put(const std::string& key, const std::string& value) {
    size_t bucket_idx = hash(key);
    auto& bucket = *buckets_[bucket_idx];
    
    std::lock_guard<std::mutex> lock(bucket.mutex);
    
    Entry* current = bucket.head.get();
    
    // Search for existing key
    while (current) {
        if (current->key == key) {
            current->value = value;
            return true;
        }
        current = current->next.get();
    }
    
    // Key not found, insert new entry at head
    auto new_entry = std::make_unique<Entry>(key, value);
    new_entry->next = std::move(bucket.head);
    bucket.head = std::move(new_entry);
    size_++;
    
    return true;
}

std::optional<std::string> HashTable::get(const std::string& key) {
    size_t bucket_idx = hash(key);
    auto& bucket = *buckets_[bucket_idx];
    
    std::lock_guard<std::mutex> lock(bucket.mutex);
    
    Entry* current = bucket.head.get();
    while (current) {
        if (current->key == key) {
            return current->value;
        }
        current = current->next.get();
    }
    
    return std::nullopt;
}

bool HashTable::del(const std::string& key) {
    size_t bucket_idx = hash(key);
    auto& bucket = *buckets_[bucket_idx];
    
    std::lock_guard<std::mutex> lock(bucket.mutex);
    
    Entry* current = bucket.head.get();
    Entry* prev = nullptr;
    
    while (current) {
        if (current->key == key) {
            // Remove entry
            if (prev == nullptr) {
                // Removing head
                bucket.head = std::move(current->next);
            } else {
                // Removing from middle/end
                prev->next = std::move(current->next);
            }
            size_--;
            return true;
        }
        prev = current;
        current = current->next.get();
    }
    
    return false;
}

bool HashTable::exists(const std::string& key) {
    return get(key).has_value();
}

std::vector<std::string> HashTable::get_all_keys() {
    std::vector<std::string> keys;
    keys.reserve(size_.load());
    
    for (const auto& bucket_ptr : buckets_) {
        auto& bucket = *bucket_ptr;
        std::lock_guard<std::mutex> lock(bucket.mutex);
        Entry* current = bucket.head.get();
        while (current) {
            keys.push_back(current->key);
            current = current->next.get();
        }
    }
    
    return keys;
}

size_t HashTable::size() const {
    return size_.load();
}

void HashTable::clear() {
    for (const auto& bucket_ptr : buckets_) {
        auto& bucket = *bucket_ptr;
        std::lock_guard<std::mutex> lock(bucket.mutex);
        bucket.head.reset();
    }
    size_ = 0;
}

std::vector<std::pair<std::string, std::string>> HashTable::get_all_entries() {
    std::vector<std::pair<std::string, std::string>> entries;
    entries.reserve(size_.load());
    
    for (const auto& bucket_ptr : buckets_) {
        auto& bucket = *bucket_ptr;
        std::lock_guard<std::mutex> lock(bucket.mutex);
        Entry* current = bucket.head.get();
        while (current) {
            entries.emplace_back(current->key, current->value);
            current = current->next.get();
        }
    }
    
    return entries;
}

} // namespace storage
} // namespace kvstore

