#include "network/client.h"
#include "common/logger.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#include <poll.h>
#include <cstring>

namespace kvstore {
namespace network {

Client::Client(const std::string& host, uint16_t port)
    : host_(host), port_(port), fd_(-1) {}

Client::~Client() {
    disconnect();
}

bool Client::connect() {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (fd_ >= 0) {
        return true; // Already connected
    }
    
    fd_ = socket(AF_INET, SOCK_STREAM, 0);
    if (fd_ < 0) {
        LOG_ERROR("Failed to create socket: ", strerror(errno));
        return false;
    }
    
    struct sockaddr_in addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port_);
    
    // Try to convert as IP address first
    if (inet_pton(AF_INET, host_.c_str(), &addr.sin_addr) <= 0) {
        // If that fails, treat as hostname and resolve it
        // Special case for "localhost"
        if (host_ == "localhost" || host_ == "127.0.0.1") {
            addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        } else {
            LOG_ERROR("Invalid address: ", host_, " (only IP addresses and 'localhost' supported)");
            close(fd_);
            fd_ = -1;
            return false;
        }
    }
    
    if (::connect(fd_, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) < 0) {
        LOG_ERROR("Failed to connect to ", host_, ":", port_, " - ", strerror(errno));
        close(fd_);
        fd_ = -1;
        return false;
    }
    
    LOG_INFO("Connected to ", host_, ":", port_);
    return true;
}

void Client::disconnect() {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (fd_ >= 0) {
        close(fd_);
        fd_ = -1;
        LOG_INFO("Disconnected from ", host_, ":", port_);
    }
}

bool Client::is_connected() const {
    return fd_ >= 0;
}

std::optional<Message> Client::send_request(const Message& request, int timeout_ms) {
    if (!send_message(request)) {
        return std::nullopt;
    }
    
    return receive_message(timeout_ms);
}

bool Client::put(const std::string& key, const std::string& value) {
    auto request = Protocol::create_put(key, value);
    auto response = send_request(request);
    
    if (!response) {
        return false;
    }
    
    return response->type == MessageType::SUCCESS;
}

std::optional<std::string> Client::get(const std::string& key) {
    auto request = Protocol::create_get(key);
    auto response = send_request(request);
    
    if (!response) {
        return std::nullopt;
    }
    
    if (response->type == MessageType::VALUE) {
        std::string value;
        if (Protocol::parse_value(response->payload, value)) {
            return value;
        }
    }
    
    return std::nullopt;
}

bool Client::del(const std::string& key) {
    auto request = Protocol::create_delete(key);
    auto response = send_request(request);
    
    if (!response) {
        return false;
    }
    
    return response->type == MessageType::SUCCESS;
}

bool Client::send_message(const Message& msg) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (fd_ < 0) {
        LOG_ERROR("Not connected");
        return false;
    }
    
    auto data = Protocol::serialize(msg);
    
    size_t sent = 0;
    while (sent < data.size()) {
        ssize_t n = send(fd_, data.data() + sent, data.size() - sent, MSG_NOSIGNAL);
        
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            LOG_ERROR("Send failed: ", strerror(errno));
            return false;
        }
        
        sent += n;
    }
    
    return true;
}

std::optional<Message> Client::receive_message(int timeout_ms) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (fd_ < 0) {
        return std::nullopt;
    }
    
    std::vector<uint8_t> buffer;
    
    // Wait for data with timeout
    struct pollfd pfd;
    pfd.fd = fd_;
    pfd.events = POLLIN;
    
    int ret = poll(&pfd, 1, timeout_ms);
    if (ret <= 0) {
        if (ret == 0) {
            LOG_ERROR("Receive timeout");
        } else {
            LOG_ERROR("Poll failed: ", strerror(errno));
        }
        return std::nullopt;
    }
    
    // Read data
    while (true) {
        char temp[4096];
        ssize_t n = recv(fd_, temp, sizeof(temp), MSG_DONTWAIT);
        
        if (n > 0) {
            buffer.insert(buffer.end(), temp, temp + n);
            
            // Try to deserialize
            auto msg = Protocol::deserialize(buffer);
            if (msg) {
                return *msg;
            }
        } else if (n == 0) {
            LOG_ERROR("Connection closed by peer");
            return std::nullopt;
        } else {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                // Try to deserialize what we have
                auto msg = Protocol::deserialize(buffer);
                if (msg) {
                    return *msg;
                }
                // Need more data, wait again
                ret = poll(&pfd, 1, timeout_ms);
                if (ret <= 0) {
                    return std::nullopt;
                }
                continue;
            } else if (errno == EINTR) {
                continue;
            } else {
                LOG_ERROR("Receive failed: ", strerror(errno));
                return std::nullopt;
            }
        }
    }
}

} // namespace network
} // namespace kvstore

