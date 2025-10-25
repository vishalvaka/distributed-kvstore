#include "network/tcp_connection.h"
#include "common/logger.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <unistd.h>
#include <cstring>

namespace kvstore {
namespace network {

TCPConnection::TCPConnection(int fd)
    : fd_(fd), connected_(true), write_offset_(0), peer_port_(0) {
    set_non_blocking();
    
    // Get peer address
    struct sockaddr_in addr;
    socklen_t addr_len = sizeof(addr);
    if (getpeername(fd_, reinterpret_cast<struct sockaddr*>(&addr), &addr_len) == 0) {
        peer_address_ = inet_ntoa(addr.sin_addr);
        peer_port_ = ntohs(addr.sin_port);
    }
    
    read_buffer_.reserve(READ_BUFFER_SIZE);
}

TCPConnection::~TCPConnection() {
    close();
}

void TCPConnection::set_non_blocking() {
    int flags = fcntl(fd_, F_GETFL, 0);
    if (flags < 0) {
        LOG_ERROR("Failed to get socket flags");
        return;
    }
    
    if (fcntl(fd_, F_SETFL, flags | O_NONBLOCK) < 0) {
        LOG_ERROR("Failed to set non-blocking mode");
    }
}

bool TCPConnection::send_message(const Message& msg) {
    if (!connected_.load()) {
        return false;
    }
    
    auto data = Protocol::serialize(msg);
    
    // Append to write buffer
    write_buffer_.insert(write_buffer_.end(), data.begin(), data.end());
    
    // Try to write immediately
    return write_from_buffer();
}

void TCPConnection::handle_read() {
    if (!read_into_buffer()) {
        close();
        return;
    }
    
    process_buffer();
}

void TCPConnection::handle_write() {
    if (!write_from_buffer()) {
        close();
    }
}

void TCPConnection::handle_error() {
    LOG_ERROR("Connection error on fd ", fd_);
    close();
}

bool TCPConnection::read_into_buffer() {
    char buffer[READ_BUFFER_SIZE];
    
    while (true) {
        ssize_t n = recv(fd_, buffer, sizeof(buffer), 0);
        
        if (n > 0) {
            read_buffer_.insert(read_buffer_.end(), buffer, buffer + n);
        } else if (n == 0) {
            // Connection closed by peer
            LOG_INFO("Connection closed by peer: ", peer_address_, ":", peer_port_);
            return false;
        } else {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                // No more data available
                return true;
            } else if (errno == EINTR) {
                // Interrupted, try again
                continue;
            } else {
                LOG_ERROR("Read error: ", strerror(errno));
                return false;
            }
        }
    }
}

void TCPConnection::process_buffer() {
    while (read_buffer_.size() >= PROTOCOL_HEADER_SIZE) {
        auto msg = Protocol::deserialize(read_buffer_);
        
        if (!msg) {
            // Incomplete message, wait for more data
            break;
        }
        
        // Calculate message size
        if (read_buffer_.size() < 9) {
            break;
        }
        
        uint32_t payload_length = Protocol::read_uint32(read_buffer_, 5);
        size_t message_size = PROTOCOL_HEADER_SIZE + payload_length;
        
        if (read_buffer_.size() < message_size) {
            break;
        }
        
        // Remove processed message from buffer
        read_buffer_.erase(read_buffer_.begin(), read_buffer_.begin() + message_size);
        
        // Call message callback
        if (message_callback_) {
            message_callback_(shared_from_this(), *msg);
        }
    }
}

bool TCPConnection::write_from_buffer() {
    while (write_offset_ < write_buffer_.size()) {
        ssize_t n = send(fd_, 
                        write_buffer_.data() + write_offset_,
                        write_buffer_.size() - write_offset_,
                        MSG_NOSIGNAL);
        
        if (n > 0) {
            write_offset_ += n;
        } else if (n == 0) {
            return false;
        } else {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                // Would block, wait for next write event
                return true;
            } else if (errno == EINTR) {
                // Interrupted, try again
                continue;
            } else {
                LOG_ERROR("Write error: ", strerror(errno));
                return false;
            }
        }
    }
    
    // All data written, clear buffer
    write_buffer_.clear();
    write_offset_ = 0;
    
    return true;
}

void TCPConnection::close() {
    if (connected_.exchange(false)) {
        if (fd_ >= 0) {
            ::close(fd_);
            fd_ = -1;
        }
        
        if (close_callback_) {
            close_callback_(shared_from_this());
        }
        
        LOG_DEBUG("Connection closed: ", peer_address_, ":", peer_port_);
    }
}

} // namespace network
} // namespace kvstore

