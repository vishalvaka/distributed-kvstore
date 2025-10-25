#pragma once

#include <string>
#include <vector>
#include <cstdint>
#include <memory>

namespace kvstore {
namespace network {

// Message types for the binary protocol
enum class MessageType : uint8_t {
    // Client operations
    PUT = 0x01,
    GET = 0x02,
    DELETE = 0x03,
    
    // Responses
    SUCCESS = 0x10,
    ERROR = 0x11,
    NOT_FOUND = 0x12,
    VALUE = 0x13,
    
    // Raft messages
    REQUEST_VOTE = 0x20,
    REQUEST_VOTE_RESPONSE = 0x21,
    APPEND_ENTRIES = 0x22,
    APPEND_ENTRIES_RESPONSE = 0x23,
    INSTALL_SNAPSHOT = 0x24,
    
    // Heartbeat
    HEARTBEAT = 0x30,
    PING = 0x31,
    PONG = 0x32
};

// Binary protocol message structure:
// [Magic: 4 bytes] [Type: 1 byte] [Length: 4 bytes] [Payload: N bytes] [Checksum: 4 bytes]

constexpr uint32_t PROTOCOL_MAGIC = 0xDEADBEEF;
constexpr size_t PROTOCOL_HEADER_SIZE = 13; // Magic + Type + Length + Checksum

struct Message {
    MessageType type;
    std::vector<uint8_t> payload;
    
    Message() : type(MessageType::PING) {}
    Message(MessageType t, std::vector<uint8_t> p) 
        : type(t), payload(std::move(p)) {}
};

class Protocol {
public:
    // Serialize message to binary format
    static std::vector<uint8_t> serialize(const Message& msg);
    
    // Deserialize binary data to message
    // Returns nullptr if incomplete or invalid
    static std::unique_ptr<Message> deserialize(const std::vector<uint8_t>& data);
    
    // Create request messages
    static Message create_put(const std::string& key, const std::string& value);
    static Message create_get(const std::string& key);
    static Message create_delete(const std::string& key);
    
    // Create response messages
    static Message create_success();
    static Message create_error(const std::string& error);
    static Message create_value(const std::string& value);
    static Message create_not_found();
    
    // Create Raft messages
    static Message create_request_vote(uint64_t term, uint64_t candidate_id,
                                      uint64_t last_log_index, uint64_t last_log_term);
    static Message create_append_entries(uint64_t term, uint64_t leader_id,
                                        uint64_t prev_log_index, uint64_t prev_log_term,
                                        const std::vector<uint8_t>& entries,
                                        uint64_t leader_commit);
    
    // Parse payloads
    static bool parse_put(const std::vector<uint8_t>& payload, 
                         std::string& key, std::string& value);
    static bool parse_get(const std::vector<uint8_t>& payload, std::string& key);
    static bool parse_delete(const std::vector<uint8_t>& payload, std::string& key);
    static bool parse_value(const std::vector<uint8_t>& payload, std::string& value);
    static bool parse_error(const std::vector<uint8_t>& payload, std::string& error);
    
    // Public for use by TCPConnection
    static uint32_t read_uint32(const std::vector<uint8_t>& data, size_t offset);
    static uint64_t read_uint64(const std::vector<uint8_t>& data, size_t offset);

private:
    static uint32_t calculate_checksum(const std::vector<uint8_t>& data);
    static void write_uint32(std::vector<uint8_t>& data, uint32_t value);
    static void write_uint64(std::vector<uint8_t>& data, uint64_t value);
};

} // namespace network
} // namespace kvstore

