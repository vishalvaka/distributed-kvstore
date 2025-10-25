#pragma once

#include <functional>
#include <unordered_map>
#include <memory>
#include <atomic>
#include <thread>
#include <vector>

namespace kvstore {
namespace network {

class EpollEventLoop {
public:
    using EventCallback = std::function<void(int fd, uint32_t events)>;
    
    EpollEventLoop();
    ~EpollEventLoop();
    
    // Start/stop event loop
    bool start();
    void stop();
    bool is_running() const { return running_.load(); }
    
    // Register file descriptor with callback
    bool add_fd(int fd, uint32_t events, EventCallback callback);
    bool modify_fd(int fd, uint32_t events);
    bool remove_fd(int fd);
    
    // Run event loop in current thread
    void run();
    
    // Run event loop in separate thread
    void run_in_thread();
    void wait();

private:
    void process_events(int timeout_ms = -1);
    
    int epoll_fd_;
    std::atomic<bool> running_;
    std::unordered_map<int, EventCallback> callbacks_;
    std::unique_ptr<std::thread> thread_;
    
    static constexpr int MAX_EVENTS = 1024;
};

} // namespace network
} // namespace kvstore

