#include "network/protocol.h"
#include "common/utils.h"
#include "common/logger.h"
#include <cstring>

namespace kvstore {
namespace network {

std::vector<uint8_t> Protocol::serialize(const Message& msg) {
    std::vector<uint8_t> data;
    
    // Magic number
    write_uint32(data, PROTOCOL_MAGIC);
    
    // Message type
    data.push_back(static_cast<uint8_t>(msg.type));
    
    // Payload length
    write_uint32(data, static_cast<uint32_t>(msg.payload.size()));
    
    // Payload
    data.insert(data.end(), msg.payload.begin(), msg.payload.end());
    
    // Checksum (over entire message including magic)
    uint32_t checksum = calculate_checksum(data);
    write_uint32(data, checksum);
    
    return data;
}

std::unique_ptr<Message> Protocol::deserialize(const std::vector<uint8_t>& data) {
    // Check minimum size
    if (data.size() < PROTOCOL_HEADER_SIZE) {
        return nullptr;
    }
    
    // Verify magic number
    uint32_t magic = read_uint32(data, 0);
    if (magic != PROTOCOL_MAGIC) {
        LOG_ERROR("Invalid magic number: ", magic);
        return nullptr;
    }
    
    // Read message type
    MessageType type = static_cast<MessageType>(data[4]);
    
    // Read payload length
    uint32_t payload_length = read_uint32(data, 5);
    
    // Check if we have complete message
    size_t expected_size = PROTOCOL_HEADER_SIZE + payload_length;
    if (data.size() < expected_size) {
        return nullptr;
    }
    
    // Verify checksum
    uint32_t received_checksum = read_uint32(data, 9 + payload_length);
    std::vector<uint8_t> data_without_checksum(data.begin(), data.begin() + 9 + payload_length);
    uint32_t calculated_checksum = calculate_checksum(data_without_checksum);
    
    if (received_checksum != calculated_checksum) {
        LOG_ERROR("Checksum mismatch");
        return nullptr;
    }
    
    // Extract payload
    std::vector<uint8_t> payload(data.begin() + 9, data.begin() + 9 + payload_length);
    
    return std::make_unique<Message>(type, std::move(payload));
}

Message Protocol::create_put(const std::string& key, const std::string& value) {
    std::vector<uint8_t> payload;
    
    // Key length
    write_uint32(payload, static_cast<uint32_t>(key.size()));
    payload.insert(payload.end(), key.begin(), key.end());
    
    // Value length
    write_uint32(payload, static_cast<uint32_t>(value.size()));
    payload.insert(payload.end(), value.begin(), value.end());
    
    return Message(MessageType::PUT, std::move(payload));
}

Message Protocol::create_get(const std::string& key) {
    std::vector<uint8_t> payload;
    
    write_uint32(payload, static_cast<uint32_t>(key.size()));
    payload.insert(payload.end(), key.begin(), key.end());
    
    return Message(MessageType::GET, std::move(payload));
}

Message Protocol::create_delete(const std::string& key) {
    std::vector<uint8_t> payload;
    
    write_uint32(payload, static_cast<uint32_t>(key.size()));
    payload.insert(payload.end(), key.begin(), key.end());
    
    return Message(MessageType::DELETE, std::move(payload));
}

Message Protocol::create_success() {
    return Message(MessageType::SUCCESS, {});
}

Message Protocol::create_error(const std::string& error) {
    std::vector<uint8_t> payload(error.begin(), error.end());
    return Message(MessageType::ERROR, std::move(payload));
}

Message Protocol::create_value(const std::string& value) {
    std::vector<uint8_t> payload(value.begin(), value.end());
    return Message(MessageType::VALUE, std::move(payload));
}

Message Protocol::create_not_found() {
    return Message(MessageType::NOT_FOUND, {});
}

Message Protocol::create_request_vote(uint64_t term, uint64_t candidate_id,
                                     uint64_t last_log_index, uint64_t last_log_term) {
    std::vector<uint8_t> payload;
    write_uint64(payload, term);
    write_uint64(payload, candidate_id);
    write_uint64(payload, last_log_index);
    write_uint64(payload, last_log_term);
    return Message(MessageType::REQUEST_VOTE, std::move(payload));
}

Message Protocol::create_append_entries(uint64_t term, uint64_t leader_id,
                                       uint64_t prev_log_index, uint64_t prev_log_term,
                                       const std::vector<uint8_t>& entries,
                                       uint64_t leader_commit) {
    std::vector<uint8_t> payload;
    write_uint64(payload, term);
    write_uint64(payload, leader_id);
    write_uint64(payload, prev_log_index);
    write_uint64(payload, prev_log_term);
    write_uint64(payload, leader_commit);
    write_uint32(payload, static_cast<uint32_t>(entries.size()));
    payload.insert(payload.end(), entries.begin(), entries.end());
    return Message(MessageType::APPEND_ENTRIES, std::move(payload));
}

bool Protocol::parse_put(const std::vector<uint8_t>& payload, 
                        std::string& key, std::string& value) {
    if (payload.size() < 8) {
        return false;
    }
    
    size_t offset = 0;
    
    // Read key
    uint32_t key_len = read_uint32(payload, offset);
    offset += 4;
    
    if (offset + key_len > payload.size()) {
        return false;
    }
    
    key.assign(payload.begin() + offset, payload.begin() + offset + key_len);
    offset += key_len;
    
    // Read value
    if (offset + 4 > payload.size()) {
        return false;
    }
    
    uint32_t value_len = read_uint32(payload, offset);
    offset += 4;
    
    if (offset + value_len > payload.size()) {
        return false;
    }
    
    value.assign(payload.begin() + offset, payload.begin() + offset + value_len);
    
    return true;
}

bool Protocol::parse_get(const std::vector<uint8_t>& payload, std::string& key) {
    if (payload.size() < 4) {
        return false;
    }
    
    uint32_t key_len = read_uint32(payload, 0);
    
    if (4 + key_len != payload.size()) {
        return false;
    }
    
    key.assign(payload.begin() + 4, payload.end());
    return true;
}

bool Protocol::parse_delete(const std::vector<uint8_t>& payload, std::string& key) {
    return parse_get(payload, key);
}

bool Protocol::parse_value(const std::vector<uint8_t>& payload, std::string& value) {
    value.assign(payload.begin(), payload.end());
    return true;
}

bool Protocol::parse_error(const std::vector<uint8_t>& payload, std::string& error) {
    error.assign(payload.begin(), payload.end());
    return true;
}

uint32_t Protocol::calculate_checksum(const std::vector<uint8_t>& data) {
    return static_cast<uint32_t>(utils::hash_bytes(data.data(), data.size()));
}

void Protocol::write_uint32(std::vector<uint8_t>& data, uint32_t value) {
    value = utils::host_to_net32(value);
    const uint8_t* bytes = reinterpret_cast<const uint8_t*>(&value);
    data.insert(data.end(), bytes, bytes + 4);
}

void Protocol::write_uint64(std::vector<uint8_t>& data, uint64_t value) {
    value = utils::host_to_net64(value);
    const uint8_t* bytes = reinterpret_cast<const uint8_t*>(&value);
    data.insert(data.end(), bytes, bytes + 8);
}

uint32_t Protocol::read_uint32(const std::vector<uint8_t>& data, size_t offset) {
    uint32_t value;
    std::memcpy(&value, data.data() + offset, 4);
    return utils::net_to_host32(value);
}

uint64_t Protocol::read_uint64(const std::vector<uint8_t>& data, size_t offset) {
    uint64_t value;
    std::memcpy(&value, data.data() + offset, 8);
    return utils::net_to_host64(value);
}

} // namespace network
} // namespace kvstore

