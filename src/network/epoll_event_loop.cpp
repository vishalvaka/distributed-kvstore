#include "network/epoll_event_loop.h"
#include "common/logger.h"
#include <sys/epoll.h>
#include <unistd.h>
#include <cstring>

namespace kvstore {
namespace network {

EpollEventLoop::EpollEventLoop() : epoll_fd_(-1), running_(false) {
    epoll_fd_ = epoll_create1(EPOLL_CLOEXEC);
    if (epoll_fd_ < 0) {
        LOG_FATAL("Failed to create epoll fd: ", strerror(errno));
    }
}

EpollEventLoop::~EpollEventLoop() {
    stop();
    if (epoll_fd_ >= 0) {
        close(epoll_fd_);
    }
}

bool EpollEventLoop::start() {
    bool expected = false;
    if (!running_.compare_exchange_strong(expected, true)) {
        return false;
    }
    
    LOG_INFO("Event loop started");
    return true;
}

void EpollEventLoop::stop() {
    running_.store(false);
    
    if (thread_ && thread_->joinable()) {
        thread_->join();
    }
    
    LOG_INFO("Event loop stopped");
}

bool EpollEventLoop::add_fd(int fd, uint32_t events, EventCallback callback) {
    struct epoll_event ev;
    std::memset(&ev, 0, sizeof(ev));
    ev.events = events;
    ev.data.fd = fd;
    
    if (epoll_ctl(epoll_fd_, EPOLL_CTL_ADD, fd, &ev) < 0) {
        LOG_ERROR("Failed to add fd ", fd, " to epoll: ", strerror(errno));
        return false;
    }
    
    callbacks_[fd] = std::move(callback);
    LOG_DEBUG("Added fd ", fd, " to event loop");
    
    return true;
}

bool EpollEventLoop::modify_fd(int fd, uint32_t events) {
    struct epoll_event ev;
    std::memset(&ev, 0, sizeof(ev));
    ev.events = events;
    ev.data.fd = fd;
    
    if (epoll_ctl(epoll_fd_, EPOLL_CTL_MOD, fd, &ev) < 0) {
        LOG_ERROR("Failed to modify fd ", fd, " in epoll: ", strerror(errno));
        return false;
    }
    
    return true;
}

bool EpollEventLoop::remove_fd(int fd) {
    if (epoll_ctl(epoll_fd_, EPOLL_CTL_DEL, fd, nullptr) < 0) {
        LOG_ERROR("Failed to remove fd ", fd, " from epoll: ", strerror(errno));
        return false;
    }
    
    callbacks_.erase(fd);
    LOG_DEBUG("Removed fd ", fd, " from event loop");
    
    return true;
}

void EpollEventLoop::run() {
    LOG_INFO("Event loop running");
    
    while (running_.load()) {
        process_events(100); // 100ms timeout
    }
}

void EpollEventLoop::run_in_thread() {
    thread_ = std::make_unique<std::thread>([this]() {
        run();
    });
}

void EpollEventLoop::wait() {
    if (thread_ && thread_->joinable()) {
        thread_->join();
    }
}

void EpollEventLoop::process_events(int timeout_ms) {
    struct epoll_event events[MAX_EVENTS];
    
    int nfds = epoll_wait(epoll_fd_, events, MAX_EVENTS, timeout_ms);
    
    if (nfds < 0) {
        if (errno == EINTR) {
            return; // Interrupted, try again
        }
        LOG_ERROR("epoll_wait failed: ", strerror(errno));
        return;
    }
    
    for (int i = 0; i < nfds; i++) {
        int fd = events[i].data.fd;
        uint32_t ev = events[i].events;
        
        auto it = callbacks_.find(fd);
        if (it != callbacks_.end()) {
            try {
                it->second(fd, ev);
            } catch (const std::exception& e) {
                LOG_ERROR("Exception in event callback for fd ", fd, ": ", e.what());
            }
        }
    }
}

} // namespace network
} // namespace kvstore

