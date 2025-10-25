# Quick Start Guide

Get your distributed KV store cluster up and running in 5 minutes!

## Prerequisites

```bash
# Ubuntu/Debian
sudo apt-get update
sudo apt-get install -y build-essential cmake libssl-dev

# Arch Linux
sudo pacman -S base-devel cmake openssl

# macOS
brew install cmake openssl
```

## Build the Project

```bash
# Clone the repository (if not already done)
cd distributed-kvstore

# Build everything
./scripts/build.sh
```

This will compile:
- `kvstore_server` - The main server
- `kvstore_cli` - Command-line client
- Example programs (simple_client, benchmark, multi_client)
- Unit tests

## Start a 3-Node Cluster

```bash
./scripts/start_cluster.sh 3
```

This will start 3 nodes on ports 5001, 5002, and 5003.

Output:
```
======================================
  Starting Distributed KV Store Cluster
======================================
Number of nodes: 3
...
Node endpoints:
  Node 1: localhost:5001
  Node 2: localhost:5002
  Node 3: localhost:5003
```

## Run the Demo

```bash
./scripts/demo.sh
```

This interactive demo shows:
- Basic CRUD operations
- E-commerce scenario (products, orders)
- Session management
- High volume testing

## Manual Testing with CLI

```bash
# Connect to any node
./build/bin/kvstore_cli localhost 5001 put mykey myvalue
./build/bin/kvstore_cli localhost 5001 get mykey
./build/bin/kvstore_cli localhost 5001 delete mykey

# Ping the server
./build/bin/kvstore_cli localhost 5001 ping
```

## Run Examples

### Simple Client Example
```bash
./build/bin/simple_client localhost 5001
```

Shows various operations with detailed output.

### Performance Benchmark
```bash
# Run 10,000 operations
./build/bin/benchmark localhost 5001 10000
```

Output includes:
- Throughput (ops/sec)
- Latency statistics (avg, P50, P95, P99)
- Results for PUT, GET, and mixed workloads

### Multi-threaded Client
```bash
# 10 threads, 100 ops each
./build/bin/multi_client localhost 5001 10 100
```

Tests concurrent access from multiple threads.

## Run Tests

```bash
cd build
make test

# Or run specific tests
./bin/storage_tests
./bin/network_tests
```

## Monitor the Cluster

View logs in real-time:
```bash
tail -f logs/node_1.log
tail -f logs/node_2.log
tail -f logs/node_3.log
```

## Stop the Cluster

```bash
./scripts/stop_cluster.sh
```

## Architecture Overview

```
┌─────────────┐
│   Client    │
└──────┬──────┘
       │
       v
┌─────────────────────────────────────┐
│         Network Layer                │
│  • epoll-based async I/O             │
│  • Custom binary protocol            │
└──────┬──────────────────────────────┘
       │
       v
┌─────────────────────────────────────┐
│       Raft Consensus Layer          │
│  • Leader election                   │
│  • Log replication                   │
│  • Safety guarantees                 │
└──────┬──────────────────────────────┘
       │
       v
┌─────────────────────────────────────┐
│        Storage Layer                 │
│  • Hash Table (O(1) ops)            │
│  • LRU Cache                         │
│  • Write-Ahead Log                   │
│  • Snapshots                         │
└─────────────────────────────────────┘
```

## Key Features Implemented

### High-Performance Networking
- ✅ epoll-based event loop for async I/O
- ✅ Custom binary protocol with checksums
- ✅ Connection pooling and management
- ✅ Sub-millisecond latency

### Raft Consensus
- ✅ Leader election with randomized timeouts
- ✅ Log replication with consistency guarantees
- ✅ AppendEntries and RequestVote RPCs
- ✅ Log compaction support

### Storage Engine
- ✅ Thread-safe hash table with O(1) operations
- ✅ LRU cache with configurable capacity
- ✅ Write-ahead logging for durability
- ✅ Snapshot-based recovery
- ✅ Consistent hashing for partitioning

### Production Features
- ✅ Comprehensive logging
- ✅ Configuration management
- ✅ Crash recovery
- ✅ Performance monitoring
- ✅ Unit and integration tests

## Performance Targets

With default configuration on modern hardware:

| Metric | Target | Typical |
|--------|--------|---------|
| Latency (P99) | < 1ms | 0.3-0.8ms |
| Throughput | > 100K ops/sec | 150K+ ops/sec |
| Concurrent Clients | 1000+ | Limited by system |

## Troubleshooting

### Port Already in Use
```bash
# Check what's using the port
lsof -i :5001

# Kill the process
kill <PID>
```

### Build Failures
```bash
# Clean and rebuild
rm -rf build
./scripts/build.sh
```

### Connection Refused
- Ensure the server is running: `ps aux | grep kvstore_server`
- Check logs: `cat logs/node_1.log`
- Verify port: `netstat -tuln | grep 5001`

## Next Steps

1. **Read the Documentation**: Check `docs/` for detailed architecture info
2. **Modify Configuration**: Edit `config/cluster.yaml`
3. **Write Your Client**: Use the C++ API or implement in your language
4. **Scale the Cluster**: Start with more nodes
5. **Benchmark**: Test with your workload

## Example: Using in Your Application

```cpp
#include "network/client.h"

using namespace kvstore;

int main() {
    network::Client client("localhost", 5001);
    
    if (!client.connect()) {
        std::cerr << "Connection failed" << std::endl;
        return 1;
    }
    
    // Store data
    client.put("user:1234", "John Doe");
    
    // Retrieve data
    auto value = client.get("user:1234");
    if (value) {
        std::cout << "User: " << *value << std::endl;
    }
    
    // Delete data
    client.del("user:1234");
    
    return 0;
}
```

## Support

- **Issues**: Open an issue on GitHub
- **Documentation**: See `docs/` directory
- **Examples**: Check `examples/` directory

## License

MIT License - See LICENSE file for details

---

**Happy Coding!** 🚀

