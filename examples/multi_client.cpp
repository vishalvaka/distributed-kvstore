#include "network/client.h"
#include "common/logger.h"
#include <iostream>
#include <thread>
#include <vector>
#include <atomic>
#include <chrono>

using namespace kvstore;

std::atomic<size_t> total_ops{0};
std::atomic<size_t> failed_ops{0};

void worker_thread(int thread_id, const std::string& host, uint16_t port, size_t num_ops) {
    network::Client client(host, port);
    
    if (!client.connect()) {
        std::cerr << "Thread " << thread_id << ": Failed to connect" << std::endl;
        failed_ops += num_ops;
        return;
    }
    
    for (size_t i = 0; i < num_ops; i++) {
        std::string key = "thread" + std::to_string(thread_id) + "_key_" + std::to_string(i);
        std::string value = "value_" + std::to_string(i);
        
        if (client.put(key, value)) {
            // Verify
            auto retrieved = client.get(key);
            if (retrieved && *retrieved == value) {
                total_ops++;
            } else {
                failed_ops++;
            }
        } else {
            failed_ops++;
        }
    }
    
    client.disconnect();
}

int main(int argc, char* argv[]) {
    Logger::instance().set_level(LogLevel::ERROR);
    
    std::string host = argc > 1 ? argv[1] : "localhost";
    uint16_t port = argc > 2 ? std::stoi(argv[2]) : 5001;
    size_t num_threads = argc > 3 ? std::stoull(argv[3]) : 10;
    size_t ops_per_thread = argc > 4 ? std::stoull(argv[4]) : 100;
    
    std::cout << "========================================" << std::endl;
    std::cout << "  Multi-Threaded Client Example" << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << "Server:          " << host << ":" << port << std::endl;
    std::cout << "Threads:         " << num_threads << std::endl;
    std::cout << "Ops per thread:  " << ops_per_thread << std::endl;
    std::cout << "Total ops:       " << (num_threads * ops_per_thread) << std::endl << std::endl;
    
    std::cout << "Starting threads..." << std::endl;
    
    auto start = std::chrono::high_resolution_clock::now();
    
    std::vector<std::thread> threads;
    for (size_t i = 0; i < num_threads; i++) {
        threads.emplace_back(worker_thread, i, host, port, ops_per_thread);
    }
    
    // Wait for all threads
    for (auto& t : threads) {
        t.join();
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    
    std::cout << "\n========================================" << std::endl;
    std::cout << "Results:" << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << "Successful ops:  " << total_ops.load() << std::endl;
    std::cout << "Failed ops:      " << failed_ops.load() << std::endl;
    std::cout << "Duration:        " << duration_ms << " ms" << std::endl;
    std::cout << "Throughput:      " << (total_ops.load() * 1000.0 / duration_ms) << " ops/sec" << std::endl;
    std::cout << "========================================" << std::endl;
    
    return 0;
}

