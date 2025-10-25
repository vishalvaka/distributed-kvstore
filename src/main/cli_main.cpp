#include "network/client.h"
#include "network/protocol.h"
#include "common/logger.h"
#include <iostream>
#include <string>
#include <sstream>

using namespace kvstore;

void print_usage() {
    std::cout << "\nUsage:" << std::endl;
    std::cout << "  kvstore_cli <host> <port> <command> [args...]" << std::endl;
    std::cout << "\nCommands:" << std::endl;
    std::cout << "  put <key> <value>  - Set a key-value pair" << std::endl;
    std::cout << "  get <key>          - Get value for a key" << std::endl;
    std::cout << "  delete <key>       - Delete a key" << std::endl;
    std::cout << "  ping               - Ping the server" << std::endl;
    std::cout << "\nExamples:" << std::endl;
    std::cout << "  kvstore_cli localhost 5001 put mykey myvalue" << std::endl;
    std::cout << "  kvstore_cli localhost 5001 get mykey" << std::endl;
    std::cout << "  kvstore_cli localhost 5001 delete mykey" << std::endl;
    std::cout << std::endl;
}

int main(int argc, char* argv[]) {
    // Suppress debug logs for CLI
    Logger::instance().set_level(LogLevel::ERROR);
    
    if (argc < 4) {
        print_usage();
        return 1;
    }
    
    std::string host = argv[1];
    uint16_t port = std::stoi(argv[2]);
    std::string command = argv[3];
    
    // Create client
    network::Client client(host, port);
    
    // Connect to server
    if (!client.connect()) {
        std::cerr << "Error: Failed to connect to " << host << ":" << port << std::endl;
        return 1;
    }
    
    // Execute command
    if (command == "put") {
        if (argc < 6) {
            std::cerr << "Error: PUT requires key and value" << std::endl;
            print_usage();
            return 1;
        }
        
        std::string key = argv[4];
        std::string value = argv[5];
        
        if (client.put(key, value)) {
            std::cout << "OK" << std::endl;
            return 0;
        } else {
            std::cerr << "Error: PUT failed" << std::endl;
            return 1;
        }
    }
    else if (command == "get") {
        if (argc < 5) {
            std::cerr << "Error: GET requires key" << std::endl;
            print_usage();
            return 1;
        }
        
        std::string key = argv[4];
        auto value = client.get(key);
        
        if (value) {
            std::cout << *value << std::endl;
            return 0;
        } else {
            std::cerr << "Error: Key not found" << std::endl;
            return 1;
        }
    }
    else if (command == "delete") {
        if (argc < 5) {
            std::cerr << "Error: DELETE requires key" << std::endl;
            print_usage();
            return 1;
        }
        
        std::string key = argv[4];
        
        bool result = client.del(key);
        if (result) {
            std::cout << "OK" << std::endl;
            return 0;
        } else {
            std::cerr << "Error: DELETE failed" << std::endl;
            return 1;
        }
    }
    else if (command == "ping") {
        auto request = network::Message(network::MessageType::PING, {});
        auto response = client.send_request(request);
        
        if (response && response->type == network::MessageType::PONG) {
            std::cout << "PONG" << std::endl;
            return 0;
        } else {
            std::cerr << "Error: No response from server" << std::endl;
            return 1;
        }
    }
    else {
        std::cerr << "Error: Unknown command: " << command << std::endl;
        print_usage();
        return 1;
    }
    
    return 0;
}

