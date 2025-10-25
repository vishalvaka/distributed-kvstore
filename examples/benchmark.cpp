#include "network/client.h"
#include "common/logger.h"
#include "common/utils.h"
#include <iostream>
#include <chrono>
#include <vector>
#include <numeric>
#include <algorithm>

using namespace kvstore;

struct BenchmarkResult {
    size_t operations;
    double duration_ms;
    double ops_per_sec;
    double avg_latency_us;
    double p50_latency_us;
    double p95_latency_us;
    double p99_latency_us;
};

BenchmarkResult run_benchmark(network::Client& client, const std::string& test_name,
                              size_t num_ops, const std::function<void()>& operation) {
    std::cout << "Running: " << test_name << " (" << num_ops << " ops)..." << std::flush;
    
    std::vector<double> latencies;
    latencies.reserve(num_ops);
    
    auto start = std::chrono::high_resolution_clock::now();
    
    for (size_t i = 0; i < num_ops; i++) {
        auto op_start = std::chrono::high_resolution_clock::now();
        operation();
        auto op_end = std::chrono::high_resolution_clock::now();
        
        auto latency_us = std::chrono::duration_cast<std::chrono::microseconds>(
            op_end - op_start).count();
        latencies.push_back(latency_us);
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        end - start).count();
    
    // Calculate statistics
    std::sort(latencies.begin(), latencies.end());
    
    BenchmarkResult result;
    result.operations = num_ops;
    result.duration_ms = duration_ms;
    result.ops_per_sec = (num_ops * 1000.0) / duration_ms;
    result.avg_latency_us = std::accumulate(latencies.begin(), latencies.end(), 0.0) / num_ops;
    result.p50_latency_us = latencies[num_ops / 2];
    result.p95_latency_us = latencies[num_ops * 95 / 100];
    result.p99_latency_us = latencies[num_ops * 99 / 100];
    
    std::cout << " Done!" << std::endl;
    
    return result;
}

void print_result(const std::string& name, const BenchmarkResult& result) {
    std::cout << "\n--- " << name << " ---" << std::endl;
    std::cout << "  Operations:    " << result.operations << std::endl;
    std::cout << "  Duration:      " << result.duration_ms << " ms" << std::endl;
    std::cout << "  Throughput:    " << static_cast<int>(result.ops_per_sec) << " ops/sec" << std::endl;
    std::cout << "  Avg Latency:   " << static_cast<int>(result.avg_latency_us) << " μs" << std::endl;
    std::cout << "  P50 Latency:   " << static_cast<int>(result.p50_latency_us) << " μs" << std::endl;
    std::cout << "  P95 Latency:   " << static_cast<int>(result.p95_latency_us) << " μs" << std::endl;
    std::cout << "  P99 Latency:   " << static_cast<int>(result.p99_latency_us) << " μs" << std::endl;
}

int main(int argc, char* argv[]) {
    Logger::instance().set_level(LogLevel::ERROR);
    
    std::string host = argc > 1 ? argv[1] : "localhost";
    uint16_t port = argc > 2 ? std::stoi(argv[2]) : 5001;
    size_t num_ops = argc > 3 ? std::stoull(argv[3]) : 10000;
    
    std::cout << "======================================" << std::endl;
    std::cout << "  KV Store Performance Benchmark" << std::endl;
    std::cout << "======================================" << std::endl;
    std::cout << "Server:     " << host << ":" << port << std::endl;
    std::cout << "Operations: " << num_ops << std::endl << std::endl;
    
    network::Client client(host, port);
    
    if (!client.connect()) {
        std::cerr << "Failed to connect to server" << std::endl;
        return 1;
    }
    
    std::cout << "Connected successfully!\n" << std::endl;
    
    // PUT benchmark
    auto put_result = run_benchmark(client, "PUT Operations", num_ops, [&, counter = size_t(0)]() mutable {
        std::string key = "bench_key_" + std::to_string(counter);
        std::string value = "value_" + std::to_string(counter);
        counter++;
        client.put(key, value);
    });
    print_result("PUT Benchmark", put_result);
    
    // GET benchmark (existing keys)
    auto get_result = run_benchmark(client, "GET Operations", num_ops, [&, counter = size_t(0)]() mutable {
        std::string key = "bench_key_" + std::to_string(counter);
        counter++;
        client.get(key);
    });
    print_result("GET Benchmark", get_result);
    
    // Mixed workload
    auto mixed_result = run_benchmark(client, "Mixed Workload (70% GET, 30% PUT)", num_ops,
        [&, counter = size_t(0)]() mutable {
            if (counter % 10 < 7) {
                // GET
                std::string key = "bench_key_" + std::to_string(utils::random_range(0, num_ops - 1));
                client.get(key);
            } else {
                // PUT
                std::string key = "bench_key_" + std::to_string(counter);
                std::string value = "value_" + std::to_string(counter);
                client.put(key, value);
            }
            counter++;
        });
    print_result("Mixed Workload", mixed_result);
    
    std::cout << "\n======================================" << std::endl;
    std::cout << "Benchmark completed!" << std::endl;
    std::cout << "======================================" << std::endl;
    
    return 0;
}

