#include "storage/lru_cache.h"
#include <gtest/gtest.h>

using namespace kvstore::storage;

TEST(LRUCacheTest, PutAndGet) {
    LRUCache cache(10);
    
    cache.put("key1", "value1");
    
    auto value = cache.get("key1");
    ASSERT_TRUE(value.has_value());
    EXPECT_EQ(*value, "value1");
}

TEST(LRUCacheTest, Eviction) {
    LRUCache cache(3);
    
    cache.put("key1", "value1");
    cache.put("key2", "value2");
    cache.put("key3", "value3");
    
    EXPECT_EQ(cache.size(), 3);
    
    // This should evict key1 (LRU)
    cache.put("key4", "value4");
    
    EXPECT_EQ(cache.size(), 3);
    EXPECT_FALSE(cache.get("key1").has_value());
    EXPECT_TRUE(cache.get("key2").has_value());
}

TEST(LRUCacheTest, UpdateMakesRecent) {
    LRUCache cache(3);
    
    cache.put("key1", "value1");
    cache.put("key2", "value2");
    cache.put("key3", "value3");
    
    // Access key1 to make it recent
    cache.get("key1");
    
    // Add new key, should evict key2 (now LRU)
    cache.put("key4", "value4");
    
    EXPECT_TRUE(cache.get("key1").has_value());
    EXPECT_FALSE(cache.get("key2").has_value());
    EXPECT_TRUE(cache.get("key3").has_value());
    EXPECT_TRUE(cache.get("key4").has_value());
}

TEST(LRUCacheTest, HitRatio) {
    LRUCache cache(10);
    
    cache.put("key1", "value1");
    
    cache.get("key1");  // Hit
    cache.get("key2");  // Miss
    cache.get("key1");  // Hit
    
    double ratio = cache.get_hit_ratio();
    EXPECT_DOUBLE_EQ(ratio, 2.0 / 3.0);
}

