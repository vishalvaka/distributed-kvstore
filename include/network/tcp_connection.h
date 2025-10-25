#pragma once

#include "network/protocol.h"
#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <atomic>

namespace kvstore {
namespace network {

class TCPConnection : public std::enable_shared_from_this<TCPConnection> {
public:
    using MessageCallback = std::function<void(std::shared_ptr<TCPConnection>, const Message&)>;
    using CloseCallback = std::function<void(std::shared_ptr<TCPConnection>)>;
    
    explicit TCPConnection(int fd);
    ~TCPConnection();
    
    int get_fd() const { return fd_; }
    bool is_connected() const { return connected_.load(); }
    
    // Send message
    bool send_message(const Message& msg);
    
    // Handle events (called by event loop)
    void handle_read();
    void handle_write();
    void handle_error();
    
    // Set callbacks
    void set_message_callback(MessageCallback cb) { message_callback_ = std::move(cb); }
    void set_close_callback(CloseCallback cb) { close_callback_ = std::move(cb); }
    
    // Close connection
    void close();
    
    // Connection info
    std::string get_peer_address() const { return peer_address_; }
    uint16_t get_peer_port() const { return peer_port_; }

private:
    bool read_into_buffer();
    void process_buffer();
    bool write_from_buffer();
    void set_non_blocking();
    
    int fd_;
    std::atomic<bool> connected_;
    
    std::vector<uint8_t> read_buffer_;
    std::vector<uint8_t> write_buffer_;
    size_t write_offset_;
    
    MessageCallback message_callback_;
    CloseCallback close_callback_;
    
    std::string peer_address_;
    uint16_t peer_port_;
    
    static constexpr size_t READ_BUFFER_SIZE = 65536;
};

} // namespace network
} // namespace kvstore

