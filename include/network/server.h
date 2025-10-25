#pragma once

#include "network/epoll_event_loop.h"
#include "network/tcp_connection.h"
#include "network/protocol.h"
#include <string>
#include <memory>
#include <unordered_map>
#include <mutex>
#include <functional>

namespace kvstore {
namespace network {

class Server {
public:
    using MessageHandler = std::function<Message(const Message&)>;
    
    Server(const std::string& host, uint16_t port);
    ~Server();
    
    bool start();
    void stop();
    bool is_running() const;
    
    // Set message handler
    void set_message_handler(MessageHandler handler) { 
        message_handler_ = std::move(handler); 
    }
    
    // Get connection count
    size_t get_connection_count() const;

private:
    void accept_connections();
    void handle_accept(int listen_fd, uint32_t events);
    void handle_message(std::shared_ptr<TCPConnection> conn, const Message& msg);
    void handle_close(std::shared_ptr<TCPConnection> conn);
    
    bool create_listen_socket();
    bool set_socket_options();
    
    std::string host_;
    uint16_t port_;
    int listen_fd_;
    
    std::unique_ptr<EpollEventLoop> event_loop_;
    std::unordered_map<int, std::shared_ptr<TCPConnection>> connections_;
    mutable std::mutex connections_mutex_;
    
    MessageHandler message_handler_;
};

} // namespace network
} // namespace kvstore

