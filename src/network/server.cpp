#include "network/server.h"
#include "common/logger.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/epoll.h>
#include <unistd.h>
#include <fcntl.h>
#include <cstring>

namespace kvstore {
namespace network {

Server::Server(const std::string& host, uint16_t port)
    : host_(host), port_(port), listen_fd_(-1),
      event_loop_(std::make_unique<EpollEventLoop>()) {}

Server::~Server() {
    stop();
}

bool Server::start() {
    if (!create_listen_socket()) {
        return false;
    }
    
    if (!event_loop_->start()) {
        LOG_ERROR("Failed to start event loop");
        return false;
    }
    
    // Add listen socket to event loop
    auto accept_handler = [this](int fd, uint32_t events) {
        handle_accept(fd, events);
    };
    
    if (!event_loop_->add_fd(listen_fd_, EPOLLIN, accept_handler)) {
        LOG_ERROR("Failed to add listen socket to event loop");
        return false;
    }
    
    // Run event loop in separate thread
    event_loop_->run_in_thread();
    
    LOG_INFO("Server started on ", host_, ":", port_);
    return true;
}

void Server::stop() {
    if (event_loop_) {
        event_loop_->stop();
    }
    
    // Close all connections
    {
        std::lock_guard<std::mutex> lock(connections_mutex_);
        for (auto& [fd, conn] : connections_) {
            conn->close();
        }
        connections_.clear();
    }
    
    if (listen_fd_ >= 0) {
        close(listen_fd_);
        listen_fd_ = -1;
    }
    
    LOG_INFO("Server stopped");
}

bool Server::is_running() const {
    return event_loop_ && event_loop_->is_running();
}

size_t Server::get_connection_count() const {
    std::lock_guard<std::mutex> lock(connections_mutex_);
    return connections_.size();
}

bool Server::create_listen_socket() {
    listen_fd_ = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_fd_ < 0) {
        LOG_ERROR("Failed to create socket: ", strerror(errno));
        return false;
    }
    
    if (!set_socket_options()) {
        close(listen_fd_);
        return false;
    }
    
    struct sockaddr_in addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port_);
    
    if (host_.empty() || host_ == "0.0.0.0") {
        addr.sin_addr.s_addr = INADDR_ANY;
    } else {
        if (inet_pton(AF_INET, host_.c_str(), &addr.sin_addr) <= 0) {
            LOG_ERROR("Invalid address: ", host_);
            close(listen_fd_);
            return false;
        }
    }
    
    if (bind(listen_fd_, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) < 0) {
        LOG_ERROR("Failed to bind to ", host_, ":", port_, " - ", strerror(errno));
        close(listen_fd_);
        return false;
    }
    
    if (listen(listen_fd_, SOMAXCONN) < 0) {
        LOG_ERROR("Failed to listen: ", strerror(errno));
        close(listen_fd_);
        return false;
    }
    
    // Set non-blocking
    int flags = fcntl(listen_fd_, F_GETFL, 0);
    fcntl(listen_fd_, F_SETFL, flags | O_NONBLOCK);
    
    return true;
}

bool Server::set_socket_options() {
    int optval = 1;
    
    // SO_REUSEADDR
    if (setsockopt(listen_fd_, SOL_SOCKET, SO_REUSEADDR, &optval, sizeof(optval)) < 0) {
        LOG_ERROR("Failed to set SO_REUSEADDR: ", strerror(errno));
        return false;
    }
    
    // SO_REUSEPORT
    if (setsockopt(listen_fd_, SOL_SOCKET, SO_REUSEPORT, &optval, sizeof(optval)) < 0) {
        LOG_WARNING("Failed to set SO_REUSEPORT: ", strerror(errno));
        // Non-fatal, continue
    }
    
    return true;
}

void Server::handle_accept(int listen_fd, uint32_t events) {
    while (true) {
        struct sockaddr_in client_addr;
        socklen_t addr_len = sizeof(client_addr);
        
        int client_fd = accept(listen_fd, 
                              reinterpret_cast<struct sockaddr*>(&client_addr),
                              &addr_len);
        
        if (client_fd < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                break; // No more connections
            } else if (errno == EINTR) {
                continue; // Interrupted, try again
            } else {
                LOG_ERROR("Accept failed: ", strerror(errno));
                break;
            }
        }
        
        // Create connection
        auto conn = std::make_shared<TCPConnection>(client_fd);
        
        // Set callbacks
        conn->set_message_callback([this](auto conn, const auto& msg) {
            handle_message(conn, msg);
        });
        
        conn->set_close_callback([this](auto conn) {
            handle_close(conn);
        });
        
        // Add to event loop
        auto read_handler = [conn](int fd, uint32_t events) {
            if (events & EPOLLIN) {
                conn->handle_read();
            }
            if (events & EPOLLOUT) {
                conn->handle_write();
            }
            if (events & (EPOLLERR | EPOLLHUP)) {
                conn->handle_error();
            }
        };
        
        event_loop_->add_fd(client_fd, EPOLLIN | EPOLLOUT | EPOLLET, read_handler);
        
        // Store connection
        {
            std::lock_guard<std::mutex> lock(connections_mutex_);
            connections_[client_fd] = conn;
        }
        
        LOG_INFO("New connection from ", conn->get_peer_address(), ":", 
                 conn->get_peer_port());
    }
}

void Server::handle_message(std::shared_ptr<TCPConnection> conn, const Message& msg) {
    LOG_DEBUG("Received message type ", static_cast<int>(msg.type), 
              " from ", conn->get_peer_address());
    
    Message response;
    
    if (message_handler_) {
        response = message_handler_(msg);
    } else {
        response = Protocol::create_error("No message handler set");
    }
    
    conn->send_message(response);
}

void Server::handle_close(std::shared_ptr<TCPConnection> conn) {
    int fd = conn->get_fd();
    
    event_loop_->remove_fd(fd);
    
    {
        std::lock_guard<std::mutex> lock(connections_mutex_);
        connections_.erase(fd);
    }
    
    LOG_INFO("Connection closed: ", conn->get_peer_address(), ":", conn->get_peer_port());
}

} // namespace network
} // namespace kvstore

