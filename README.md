# Distributed Key-Value Store

A high-performance, fault-tolerant distributed key-value store built from scratch in C++, implementing the Raft consensus algorithm for strong consistency guarantees.

## 🎯 Project Overview

This project demonstrates advanced distributed systems concepts by building a production-ready distributed database with:

- **Raft Consensus Protocol**: Leader election, log replication, and cluster membership management
- **High-Performance Networking**: epoll-based async I/O with custom binary protocol for sub-millisecond latency
- **Fault Tolerance**: Automatic leader failover, data replication, and crash recovery
- **Production Features**: Write-ahead logging (WAL), snapshot-based recovery, consistent hashing for data partitioning

## 🏗️ Architecture

```
┌─────────────────────────────────────────────────────────────┐
│                         Client Layer                         │
└─────────────────────────────────────────────────────────────┘
                              │
                              ▼
┌─────────────────────────────────────────────────────────────┐
│                      Network Layer                           │
│  • epoll-based event loop                                    │
│  • Custom binary protocol                                    │
│  • Connection pooling                                        │
└─────────────────────────────────────────────────────────────┘
                              │
                              ▼
┌─────────────────────────────────────────────────────────────┐
│                      Raft Consensus                          │
│  • Leader Election                                           │
│  • Log Replication                                           │
│  • Membership Changes                                        │
└─────────────────────────────────────────────────────────────┘
                              │
                              ▼
┌─────────────────────────────────────────────────────────────┐
│                      Storage Layer                           │
│  • Write-Ahead Log (WAL)    • LRU Cache                      │
│  • Snapshot Management      • Hash Table Engine              │
│  • Data Partitioning        • Consistent Hashing             │
└─────────────────────────────────────────────────────────────┘
```

## ✨ Key Features

### Raft Consensus Protocol
- **Leader Election**: Automatic leader election with randomized timeouts
- **Log Replication**: Strongly consistent log replication across cluster
- **Safety Guarantees**: Log Matching Property, Leader Completeness, State Machine Safety
- **Membership Changes**: Dynamic cluster reconfiguration

### High-Performance Networking
- **Async I/O**: epoll-based event loop for handling thousands of concurrent connections
- **Custom Protocol**: Binary protocol optimized for minimal overhead
- **Zero-Copy**: Efficient buffer management and data transfer
- **Connection Management**: Pooling, keep-alive, and graceful shutdown

### Storage Engine
- **Hash Table**: High-performance hash table with O(1) operations
- **LRU Cache**: Memory-efficient caching layer with configurable eviction
- **Write-Ahead Log**: Durability guarantees with crash recovery
- **Snapshots**: Periodic snapshots for fast recovery and log compaction

### Data Partitioning
- **Consistent Hashing**: Minimal data movement during cluster changes
- **Replication**: Configurable replication factor for fault tolerance
- **Load Balancing**: Even distribution of data across nodes

## 🚀 Getting Started

### Prerequisites

```bash
# C++ compiler with C++17 support
sudo apt-get install build-essential

# CMake 3.15+
sudo apt-get install cmake

# Additional dependencies
sudo apt-get install libssl-dev libgtest-dev
```

### Building the Project

```bash
# Clone the repository
git clone https://github.com/YOUR_USERNAME/distributed-kvstore.git
cd distributed-kvstore

# Build
mkdir build && cd build
cmake ..
make -j$(nproc)

# Run tests
make test
```

### Running a Cluster

```bash
# Start a 3-node cluster
./scripts/start_cluster.sh 3

# Run example client
./build/bin/kvstore_client
```

## 📚 Usage Examples

### C++ Client API

```cpp
#include "kvstore/client.h"

int main() {
    // Connect to cluster
    kvstore::Client client({"localhost:5001", "localhost:5002", "localhost:5003"});
    
    // Put operation
    client.put("user:1234", "John Doe");
    
    // Get operation
    auto value = client.get("user:1234");
    std::cout << "Value: " << value << std::endl;
    
    // Delete operation
    client.del("user:1234");
    
    return 0;
}
```

### Command-Line Interface

```bash
# Put a key-value pair
./kvstore-cli put mykey myvalue

# Get a value
./kvstore-cli get mykey

# Delete a key
./kvstore-cli delete mykey

# List all keys
./kvstore-cli keys
```

## 🔧 Configuration

Edit `config/cluster.yaml` to configure your cluster:

```yaml
cluster:
  nodes:
    - id: 1
      host: localhost
      port: 5001
    - id: 2
      host: localhost
      port: 5002
    - id: 3
      host: localhost
      port: 5003

raft:
  election_timeout_ms: 150-300
  heartbeat_interval_ms: 50
  
storage:
  wal_dir: ./data/wal
  snapshot_dir: ./data/snapshots
  cache_size_mb: 256
```

## 🧪 Testing

```bash
# Run all tests
make test

# Run specific test suite
./build/bin/raft_tests
./build/bin/network_tests
./build/bin/storage_tests

# Run integration tests
./tests/integration/run_all.sh
```

## 📊 Performance Benchmarks

Target performance metrics:
- **Latency**: < 1ms for single operations (P99)
- **Throughput**: > 100K ops/sec per node
- **Availability**: 99.99% uptime with 3-node cluster
- **Consistency**: Linearizable reads and writes

## 🗺️ Roadmap

- [x] Project setup and architecture design
- [ ] Core Raft consensus implementation
  - [ ] Leader election
  - [ ] Log replication
  - [ ] Persistence
- [ ] Network layer with epoll
  - [ ] Event loop
  - [ ] Binary protocol
  - [ ] Connection management
- [ ] Storage engine
  - [ ] Hash table
  - [ ] LRU cache
  - [ ] WAL
  - [ ] Snapshots
- [ ] Data partitioning
  - [ ] Consistent hashing
  - [ ] Replication
- [ ] Client library and CLI
- [ ] Testing and benchmarking
- [ ] Documentation and examples

## 📖 Documentation

- [Architecture Design](docs/architecture.md)
- [Raft Protocol Implementation](docs/raft.md)
- [Network Protocol Specification](docs/protocol.md)
- [Storage Engine Design](docs/storage.md)
- [API Reference](docs/api.md)

## 🤝 Contributing

Contributions are welcome! Please read our [Contributing Guide](CONTRIBUTING.md) for details.

## 📄 License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

## 🙏 Acknowledgments

- [Raft Consensus Algorithm](https://raft.github.io/) by Diego Ongaro and John Ousterhout
- [Redis](https://redis.io/) for storage engine inspiration
- [etcd](https://etcd.io/) for Raft implementation reference

## 📧 Contact

For questions or feedback, please open an issue on GitHub.

---

**Built with ❤️ for learning distributed systems**

