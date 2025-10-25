#pragma once

#include "network/protocol.h"
#include <string>
#include <memory>
#include <optional>
#include <mutex>

namespace kvstore {
namespace network {

class Client {
public:
    Client(const std::string& host, uint16_t port);
    ~Client();
    
    // Connect to server
    bool connect();
    void disconnect();
    bool is_connected() const;
    
    // Send message and wait for response
    std::optional<Message> send_request(const Message& request, int timeout_ms = 5000);
    
    // KV operations
    bool put(const std::string& key, const std::string& value);
    std::optional<std::string> get(const std::string& key);
    bool del(const std::string& key);

private:
    bool send_message(const Message& msg);
    std::optional<Message> receive_message(int timeout_ms);
    
    std::string host_;
    uint16_t port_;
    int fd_;
    std::mutex mutex_;
};

} // namespace network
} // namespace kvstore

