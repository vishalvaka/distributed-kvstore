#include "network/protocol.h"
#include <gtest/gtest.h>

using namespace kvstore::network;

TEST(ProtocolTest, SerializeDeserialize) {
    Message original(MessageType::PUT, {1, 2, 3, 4, 5});
    
    auto serialized = Protocol::serialize(original);
    auto deserialized = Protocol::deserialize(serialized);
    
    ASSERT_NE(deserialized, nullptr);
    EXPECT_EQ(deserialized->type, original.type);
    EXPECT_EQ(deserialized->payload, original.payload);
}

TEST(ProtocolTest, PutMessage) {
    auto msg = Protocol::create_put("mykey", "myvalue");
    
    EXPECT_EQ(msg.type, MessageType::PUT);
    
    std::string key, value;
    EXPECT_TRUE(Protocol::parse_put(msg.payload, key, value));
    EXPECT_EQ(key, "mykey");
    EXPECT_EQ(value, "myvalue");
}

TEST(ProtocolTest, GetMessage) {
    auto msg = Protocol::create_get("mykey");
    
    EXPECT_EQ(msg.type, MessageType::GET);
    
    std::string key;
    EXPECT_TRUE(Protocol::parse_get(msg.payload, key));
    EXPECT_EQ(key, "mykey");
}

TEST(ProtocolTest, ResponseMessages) {
    auto success = Protocol::create_success();
    EXPECT_EQ(success.type, MessageType::SUCCESS);
    
    auto error = Protocol::create_error("test error");
    EXPECT_EQ(error.type, MessageType::ERROR);
    
    auto value = Protocol::create_value("test value");
    EXPECT_EQ(value.type, MessageType::VALUE);
    
    auto not_found = Protocol::create_not_found();
    EXPECT_EQ(not_found.type, MessageType::NOT_FOUND);
}

TEST(ProtocolTest, InvalidMessage) {
    std::vector<uint8_t> invalid = {1, 2, 3};
    auto msg = Protocol::deserialize(invalid);
    
    EXPECT_EQ(msg, nullptr);
}

