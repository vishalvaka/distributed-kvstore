#include "storage/hash_table.h"
#include <gtest/gtest.h>

using namespace kvstore::storage;

TEST(HashTableTest, PutAndGet) {
    HashTable ht;
    
    EXPECT_TRUE(ht.put("key1", "value1"));
    
    auto value = ht.get("key1");
    ASSERT_TRUE(value.has_value());
    EXPECT_EQ(*value, "value1");
}

TEST(HashTableTest, GetNonExistent) {
    HashTable ht;
    
    auto value = ht.get("nonexistent");
    EXPECT_FALSE(value.has_value());
}

TEST(HashTableTest, Update) {
    HashTable ht;
    
    ht.put("key1", "value1");
    ht.put("key1", "value2");
    
    auto value = ht.get("key1");
    ASSERT_TRUE(value.has_value());
    EXPECT_EQ(*value, "value2");
}

TEST(HashTableTest, Delete) {
    HashTable ht;
    
    ht.put("key1", "value1");
    EXPECT_TRUE(ht.del("key1"));
    
    auto value = ht.get("key1");
    EXPECT_FALSE(value.has_value());
}

TEST(HashTableTest, Size) {
    HashTable ht;
    
    EXPECT_EQ(ht.size(), 0);
    
    ht.put("key1", "value1");
    EXPECT_EQ(ht.size(), 1);
    
    ht.put("key2", "value2");
    EXPECT_EQ(ht.size(), 2);
    
    ht.del("key1");
    EXPECT_EQ(ht.size(), 1);
}

TEST(HashTableTest, MultipleKeys) {
    HashTable ht;
    
    for (int i = 0; i < 100; i++) {
        std::string key = "key" + std::to_string(i);
        std::string value = "value" + std::to_string(i);
        ht.put(key, value);
    }
    
    EXPECT_EQ(ht.size(), 100);
    
    for (int i = 0; i < 100; i++) {
        std::string key = "key" + std::to_string(i);
        auto value = ht.get(key);
        ASSERT_TRUE(value.has_value());
        EXPECT_EQ(*value, "value" + std::to_string(i));
    }
}

