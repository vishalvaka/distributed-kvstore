#include "storage/wal.h"
#include <gtest/gtest.h>
#include <filesystem>

using namespace kvstore::storage;

class WALTest : public ::testing::Test {
protected:
    void SetUp() override {
        test_dir_ = "./test_wal_data";
        std::filesystem::create_directories(test_dir_);
    }
    
    void TearDown() override {
        std::filesystem::remove_all(test_dir_);
    }
    
    std::string test_dir_;
};

TEST_F(WALTest, AppendAndRead) {
    {
        WriteAheadLog wal(test_dir_);
        
        WALEntry entry1(WALEntryType::PUT, "key1", "value1", 1000, 1);
        WALEntry entry2(WALEntryType::PUT, "key2", "value2", 2000, 2);
        
        EXPECT_TRUE(wal.append(entry1));
        EXPECT_TRUE(wal.append(entry2));
        EXPECT_TRUE(wal.sync());
    }
    
    // Read from new WAL instance
    {
        WriteAheadLog wal(test_dir_);
        auto entries = wal.read_all();
        
        ASSERT_EQ(entries.size(), 2);
        EXPECT_EQ(entries[0].key, "key1");
        EXPECT_EQ(entries[0].value, "value1");
        EXPECT_EQ(entries[1].key, "key2");
        EXPECT_EQ(entries[1].value, "value2");
    }
}

TEST_F(WALTest, DeleteEntry) {
    WriteAheadLog wal(test_dir_);
    
    WALEntry entry(WALEntryType::DELETE, "key1", "", 1000, 1);
    
    EXPECT_TRUE(wal.append(entry));
    
    auto entries = wal.read_all();
    ASSERT_EQ(entries.size(), 1);
    EXPECT_EQ(entries[0].type, WALEntryType::DELETE);
}

