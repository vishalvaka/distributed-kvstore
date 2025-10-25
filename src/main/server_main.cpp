#include "common/logger.h"
#include "common/config.h"
#include "common/utils.h"
#include "network/server.h"
#include "network/protocol.h"
#include "raft/raft_node.h"
#include "storage/hash_table.h"
#include <iostream>
#include <signal.h>
#include <memory>

using namespace kvstore;

static bool running = true;

void signal_handler(int signal) {
    if (signal == SIGINT || signal == SIGTERM) {
        LOG_INFO("Received shutdown signal");
        running = false;
    }
}

int main(int argc, char* argv[]) {
    // Set up signal handlers
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    
    // Initialize logger
    Logger::instance().set_level(LogLevel::INFO);
    
    LOG_INFO("====================================");
    LOG_INFO("  Distributed KV Store Server v1.0");
    LOG_INFO("====================================");
    
    // Load configuration
    auto& config = Config::instance();
    
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " --node-id <id> --host <host> --port <port> --peers <id:host:port,...>" << std::endl;
        std::cerr << "Example: " << argv[0] << " --node-id 1 --host 0.0.0.0 --port 5001 --peers 2:localhost:5002,3:localhost:5003" << std::endl;
        return 1;
    }
    
    if (!config.load_from_args(argc, argv)) {
        LOG_ERROR("Failed to load configuration");
        return 1;
    }
    
    const auto& self_node = config.get_self_node();
    
    if (self_node.id == 0 || self_node.port == 0) {
        LOG_ERROR("Invalid node configuration");
        return 1;
    }
    
    LOG_INFO("Starting node ", self_node.id, " on ", self_node.host, ":", self_node.port);
    
    // Create Raft node
    std::string data_dir = "./data/node_" + std::to_string(self_node.id);
    auto raft_node = std::make_unique<raft::RaftNode>(self_node.id, data_dir);
    
    // Add peer nodes
    for (const auto& peer : config.get_cluster_nodes()) {
        if (peer.id != self_node.id) {
            raft_node->add_peer(peer.id, peer.host, peer.port);
            LOG_INFO("Added peer: node ", peer.id, " at ", peer.host, ":", peer.port);
        }
    }
    
    // Create simple KV store for demo (without Raft for now)
    auto store = std::make_unique<storage::HashTable>();
    
    // Create and configure server
    auto server = std::make_unique<network::Server>(
        self_node.host.empty() ? "0.0.0.0" : self_node.host,
        self_node.port
    );
    
    // Set message handler
    server->set_message_handler([&store](const network::Message& msg) -> network::Message {
        switch (msg.type) {
            case network::MessageType::PUT: {
                std::string key, value;
                if (network::Protocol::parse_put(msg.payload, key, value)) {
                    LOG_INFO("PUT ", key, " = ", value);
                    store->put(key, value);
                    return network::Protocol::create_success();
                }
                return network::Protocol::create_error("Failed to parse PUT request");
            }
            
            case network::MessageType::GET: {
                std::string key;
                if (network::Protocol::parse_get(msg.payload, key)) {
                    LOG_INFO("GET ", key);
                    auto value = store->get(key);
                    if (value) {
                        return network::Protocol::create_value(*value);
                    }
                    return network::Protocol::create_not_found();
                }
                return network::Protocol::create_error("Failed to parse GET request");
            }
            
            case network::MessageType::DELETE: {
                std::string key;
                if (network::Protocol::parse_delete(msg.payload, key)) {
                    LOG_INFO("DELETE ", key);
                    if (store->del(key)) {
                        return network::Protocol::create_success();
                    }
                    return network::Protocol::create_not_found();
                }
                return network::Protocol::create_error("Failed to parse DELETE request");
            }
            
            case network::MessageType::PING: {
                return network::Message(network::MessageType::PONG, {});
            }
            
            default:
                return network::Protocol::create_error("Unknown message type");
        }
    });
    
    // Start server
    if (!server->start()) {
        LOG_ERROR("Failed to start server");
        return 1;
    }
    
    LOG_INFO("Server started successfully");
    LOG_INFO("Listening on ", self_node.host, ":", self_node.port);
    LOG_INFO("Press Ctrl+C to shutdown");
    
    // Main loop
    while (running) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        
        // Log statistics
        static uint64_t last_log_time = 0;
        uint64_t now = utils::current_time_ms();
        if (now - last_log_time > 10000) {
            LOG_INFO("Active connections: ", server->get_connection_count(), 
                     ", KV pairs: ", store->size());
            last_log_time = now;
        }
    }
    
    // Cleanup
    LOG_INFO("Shutting down...");
    server->stop();
    
    LOG_INFO("Server stopped");
    return 0;
}

