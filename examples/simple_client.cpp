#include "network/client.h"
#include "common/logger.h"
#include <iostream>
#include <thread>
#include <chrono>

using namespace kvstore;

int main(int argc, char* argv[]) {
    Logger::instance().set_level(LogLevel::INFO);
    
    std::string host = argc > 1 ? argv[1] : "localhost";
    uint16_t port = argc > 2 ? std::stoi(argv[2]) : 5001;
    
    std::cout << "==================================" << std::endl;
    std::cout << "  Simple KV Store Client Example" << std::endl;
    std::cout << "==================================" << std::endl;
    std::cout << "Connecting to " << host << ":" << port << std::endl << std::endl;
    
    // Create client
    network::Client client(host, port);
    
    // Connect
    if (!client.connect()) {
        std::cerr << "Failed to connect to server" << std::endl;
        return 1;
    }
    
    std::cout << "Connected successfully!" << std::endl << std::endl;
    
    // Example operations
    std::cout << "--- Basic Operations ---" << std::endl;
    
    // PUT operation
    std::cout << "1. PUT user:1001 -> John Doe" << std::endl;
    if (client.put("user:1001", "John Doe")) {
        std::cout << "   ✓ Success" << std::endl;
    } else {
        std::cout << "   ✗ Failed" << std::endl;
    }
    
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    // GET operation
    std::cout << "2. GET user:1001" << std::endl;
    auto value = client.get("user:1001");
    if (value) {
        std::cout << "   ✓ Value: " << *value << std::endl;
    } else {
        std::cout << "   ✗ Not found" << std::endl;
    }
    
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    // Update operation
    std::cout << "3. PUT user:1001 -> Jane Smith (update)" << std::endl;
    if (client.put("user:1001", "Jane Smith")) {
        std::cout << "   ✓ Success" << std::endl;
    }
    
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    // GET updated value
    std::cout << "4. GET user:1001" << std::endl;
    value = client.get("user:1001");
    if (value) {
        std::cout << "   ✓ Value: " << *value << std::endl;
    }
    
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    // Multiple keys
    std::cout << "\n--- Multiple Keys ---" << std::endl;
    std::vector<std::pair<std::string, std::string>> test_data = {
        {"product:1", "Laptop"},
        {"product:2", "Mouse"},
        {"product:3", "Keyboard"},
        {"order:1001", "pending"},
        {"order:1002", "completed"}
    };
    
    for (const auto& [key, val] : test_data) {
        std::cout << "PUT " << key << " -> " << val << std::endl;
        client.put(key, val);
    }
    
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    std::cout << "\nReading back:" << std::endl;
    for (const auto& [key, _] : test_data) {
        auto v = client.get(key);
        if (v) {
            std::cout << "  " << key << " = " << *v << std::endl;
        }
    }
    
    // DELETE operation
    std::cout << "\n--- Delete Operation ---" << std::endl;
    std::cout << "DELETE product:2" << std::endl;
    if (client.del("product:2")) {
        std::cout << "   ✓ Deleted" << std::endl;
    }
    
    std::cout << "GET product:2 (should not exist)" << std::endl;
    value = client.get("product:2");
    if (!value) {
        std::cout << "   ✓ Not found (as expected)" << std::endl;
    } else {
        std::cout << "   ✗ Still exists!" << std::endl;
    }
    
    std::cout << "\n==================================" << std::endl;
    std::cout << "Demo completed successfully!" << std::endl;
    std::cout << "==================================" << std::endl;
    
    client.disconnect();
    return 0;
}

