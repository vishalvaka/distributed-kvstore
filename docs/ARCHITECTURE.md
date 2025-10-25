# Distributed Key-Value Store - Architecture Documentation

## Table of Contents
1. [System Overview](#system-overview)
2. [Component Architecture](#component-architecture)
3. [Network Layer](#network-layer)
4. [Raft Consensus Protocol](#raft-consensus-protocol)
5. [Storage Engine](#storage-engine)
6. [Data Flow](#data-flow)
7. [Failure Scenarios](#failure-scenarios)
8. [Performance Optimizations](#performance-optimizations)

## System Overview

This distributed key-value store is built from scratch in C++17 to demonstrate advanced distributed systems concepts. It implements the Raft consensus algorithm for strong consistency, uses epoll for high-performance async I/O, and includes production features like write-ahead logging and snapshot-based recovery.

### Design Goals

1. **Strong Consistency**: Linearizable reads and writes via Raft consensus
2. **High Performance**: Sub-millisecond latency, 100K+ ops/sec throughput
3. **Fault Tolerance**: Automatic failover, data replication, crash recovery
4. **Scalability**: Horizontal scaling via data partitioning
5. **Production Ready**: WAL, snapshots, monitoring, comprehensive testing

### Technology Stack

- **Language**: C++17
- **Build System**: CMake
- **I/O Model**: epoll-based async I/O
- **Consensus**: Raft protocol
- **Testing**: Google Test
- **Serialization**: Custom binary protocol

## Component Architecture

```
┌─────────────────────────────────────────────────────────────┐
│                        Application Layer                     │
│                  (Server Main, CLI Client)                   │
└────────────────────────┬────────────────────────────────────┘
                         │
    ┌────────────────────┴────────────────────┐
    │                                          │
┌───▼────────────────────┐        ┌───────────▼──────────────┐
│   Network Layer        │        │   Raft Consensus         │
│  - EpollEventLoop      │◄──────►│   - RaftNode             │
│  - TCPConnection       │        │   - Log Replication      │
│  - Protocol            │        │   - Leader Election      │
│  - Server/Client       │        │   - State Machine        │
└────────┬───────────────┘        └───────────┬──────────────┘
         │                                     │
         └──────────────┬──────────────────────┘
                        │
         ┌──────────────▼──────────────────┐
         │       Storage Layer              │
         │  - HashTable (O(1) KV Store)    │
         │  - LRUCache (Memory Cache)      │
         │  - WriteAheadLog (Durability)   │
         │  - SnapshotManager (Recovery)   │
         │  - ConsistentHash (Partition)   │
         └─────────────────────────────────┘
```

### Layer Responsibilities

#### Common Layer
- **Logger**: Thread-safe logging with levels and timestamps
- **Config**: Configuration management from files and CLI args
- **Utils**: Hash functions, time utilities, file operations, endianness conversion

#### Network Layer
- **EpollEventLoop**: Event-driven I/O multiplexing using epoll
- **TCPConnection**: Connection management with buffered I/O
- **Protocol**: Binary message serialization/deserialization
- **Server**: Accept connections and handle client requests
- **Client**: Connect to servers and send requests

#### Raft Layer
- **RaftNode**: Core Raft implementation with state management
- **Log**: Replicated log with compaction support
- **StateMachine**: Apply committed commands to KV store
- **RPC**: Request/response structures for Raft messages

#### Storage Layer
- **HashTable**: Thread-safe hash table with chaining
- **LRUCache**: Least-recently-used cache with eviction
- **WriteAheadLog**: Persistent log for crash recovery
- **SnapshotManager**: Periodic snapshots for fast recovery
- **ConsistentHash**: Hash ring for data partitioning

## Network Layer

### epoll-based Event Loop

The network layer uses Linux's `epoll` system call for efficient I/O multiplexing:

```cpp
while (running) {
    int nfds = epoll_wait(epoll_fd, events, MAX_EVENTS, timeout);
    
    for (int i = 0; i < nfds; i++) {
        int fd = events[i].data.fd;
        uint32_t ev = events[i].events;
        
        // Handle events via callback
        callbacks[fd](fd, ev);
    }
}
```

**Advantages**:
- O(1) scalability regardless of number of connections
- Edge-triggered mode for high performance
- Single thread handles thousands of connections

### Binary Protocol

Custom binary protocol optimized for minimal overhead:

```
[Magic: 4B][Type: 1B][Length: 4B][Payload: NB][Checksum: 4B]
```

- **Magic Number**: 0xDEADBEEF for protocol validation
- **Message Type**: Operation identifier (PUT, GET, DELETE, etc.)
- **Length**: Payload size for framing
- **Payload**: Variable-length data
- **Checksum**: FNV-1a hash for integrity

**Benefits**:
- 13-byte header overhead only
- Fast serialization/deserialization
- Built-in integrity checking
- Type-safe message handling

### Connection Management

Each connection maintains:
- **Read Buffer**: Accumulate incoming data until complete message
- **Write Buffer**: Queue outgoing messages
- **Non-blocking I/O**: Never blocks on socket operations
- **Callbacks**: Message handler and close handler

## Raft Consensus Protocol

### State Machine Replication

Raft ensures all nodes apply the same commands in the same order:

```
Client → Leader → Replicate Log → Commit → Apply to State Machine
```

### Node States

1. **Follower**
   - Default state
   - Responds to RPCs from candidates and leaders
   - Converts to candidate if election timeout

2. **Candidate**
   - Requests votes from other nodes
   - Becomes leader if wins majority
   - Returns to follower if discovers current leader

3. **Leader**
   - Handles all client requests
   - Replicates log entries to followers
   - Sends periodic heartbeats

### Leader Election

```cpp
void start_election() {
    // Increment term and vote for self
    current_term++;
    voted_for = node_id;
    state = CANDIDATE;
    
    // Request votes from all peers
    for (peer : peers) {
        send_request_vote(peer);
    }
    
    // If majority grants votes, become leader
    if (votes >= majority) {
        become_leader();
    }
}
```

**Safety Properties**:
- At most one leader per term
- Leader has all committed entries
- Elections resolve quickly (typically < 150ms)

### Log Replication

```cpp
void replicate_log() {
    for (peer : peers) {
        AppendEntriesRequest req;
        req.term = current_term;
        req.prev_log_index = next_index[peer] - 1;
        req.prev_log_term = log.get_term(req.prev_log_index);
        req.entries = log.get_entries_from(next_index[peer]);
        req.leader_commit = commit_index;
        
        send_append_entries(peer, req);
    }
}
```

**Consistency Guarantees**:
- Log Matching Property: Same index and term → same entry
- Leader Completeness: Committed entries never lost
- State Machine Safety: All nodes apply same commands

### Commit Rules

An entry is committed when:
1. Stored on majority of servers
2. At least one entry from current term is committed

```cpp
void advance_commit_index() {
    for (n = commit_index + 1; n <= last_log_index; n++) {
        if (log.get_term(n) == current_term) {
            int replicas = count_replicas(n);
            if (replicas >= majority) {
                commit_index = n;
            }
        }
    }
}
```

## Storage Engine

### Hash Table

Thread-safe hash table with separate chaining:

```cpp
struct HashTable {
    vector<Bucket> buckets;  // Fixed size buckets
    
    struct Bucket {
        mutex mutex;         // Per-bucket locking
        Entry* head;         // Linked list of entries
    };
};
```

**Performance**:
- O(1) average case for get/put/delete
- Fine-grained locking for concurrency
- Minimal lock contention

### LRU Cache

Evicts least-recently-used items when full:

```cpp
struct LRUCache {
    list<Entry> cache_list;              // Doubly-linked list
    unordered_map<Key, Iterator> index;  // Fast lookup
    
    void put(key, value) {
        if (exists) {
            move_to_front(key);
        } else {
            if (full) evict_lru();
            add_to_front(key, value);
        }
    }
};
```

**Properties**:
- O(1) get, put, eviction
- Configurable capacity
- Hit/miss statistics

### Write-Ahead Log (WAL)

Ensures durability by writing operations to disk before applying:

```cpp
WALEntry entry;
entry.type = PUT;
entry.key = "user:123";
entry.value = "data";
entry.timestamp = now();
entry.index = log_index;

wal.append(entry);
wal.sync();  // fsync to disk

// Now safe to apply to memory
```

**Recovery Process**:
1. Read all WAL entries on startup
2. Replay operations in order
3. Rebuild in-memory state
4. Resume normal operation

### Snapshots

Periodic snapshots for fast recovery and log compaction:

```cpp
void create_snapshot(index, term) {
    // Save all key-value pairs to file
    save_metadata(index, term, timestamp);
    
    for (entry : store) {
        save_entry(entry.key, entry.value);
    }
    
    // Truncate WAL before snapshot index
    wal.checkpoint(index);
}
```

**Benefits**:
- Fast startup (no need to replay entire log)
- Bounded disk usage
- Network transfer for new nodes

### Consistent Hashing

Distribute data across nodes with minimal rebalancing:

```cpp
class ConsistentHash {
    map<uint64_t, string> ring;  // Hash → Node
    
    void add_node(node) {
        // Add virtual nodes for balance
        for (i = 0; i < 150; i++) {
            hash = hash_function(node + "#" + i);
            ring[hash] = node;
        }
    }
    
    string get_node(key) {
        hash = hash_function(key);
        // Find first node >= hash
        return ring.lower_bound(hash)->second;
    }
};
```

**Advantages**:
- O(log N) node lookup
- Only K/N keys move when adding/removing nodes
- Uniform distribution with virtual nodes

## Data Flow

### Write Operation

```
1. Client → PUT("key", "value") → Leader
2. Leader → Append to log (uncommitted)
3. Leader → Send AppendEntries RPCs to followers
4. Followers → Append to their logs
5. Followers → Reply success to leader
6. Leader → Mark entry as committed (majority received)
7. Leader → Apply to state machine
8. Leader → Reply success to client
9. Leader → Notify followers of commit in next heartbeat
10. Followers → Apply committed entries
```

### Read Operation

**Option 1: Leader Reads (Implemented)**
```
1. Client → GET("key") → Leader
2. Leader → Read from state machine
3. Leader → Reply value to client
```

**Option 2: Follower Reads (Future)**
```
1. Client → GET("key") → Follower
2. Follower → Check if leader is alive (heartbeat)
3. Follower → Read from state machine
4. Follower → Reply value to client
```

### Failure Recovery

```
1. Node crashes
2. Leader detects via heartbeat timeout
3. Leader marks node as unavailable
4. Continue serving with remaining nodes
5. Node restarts
6. Node loads latest snapshot
7. Node replays WAL entries
8. Node rejoins cluster
9. Leader sends missing log entries
10. Node catches up and resumes
```

## Failure Scenarios

### Leader Failure

1. **Detection**: Followers don't receive heartbeats
2. **Election**: Followers become candidates
3. **Resolution**: New leader elected (typically < 300ms)
4. **Recovery**: New leader replicates missing entries

### Network Partition

**Scenario**: Network splits into two groups

```
Group A: [Node1, Node2] (2 nodes)
Group B: [Node3]        (1 node)
```

**Resolution**:
- Group A maintains majority → continues serving
- Group B cannot achieve majority → read-only mode
- When partition heals → Node3 catches up

### Follower Failure

1. Leader continues with remaining nodes
2. Failed node's log falls behind
3. When node recovers, leader sends missing entries
4. Node applies entries and catches up

### Split Brain Prevention

Raft prevents split brain via:
- **Majority rule**: Need N/2+1 votes to commit
- **Term numbers**: Higher term always wins
- **Log matching**: Consistent view of history

## Performance Optimizations

### Network Optimizations

1. **Zero-Copy**: Minimize data copying in buffers
2. **Batch Writes**: Combine multiple operations
3. **Connection Pooling**: Reuse connections
4. **Edge-Triggered epoll**: Reduce system calls

### Storage Optimizations

1. **Fine-Grained Locking**: Per-bucket locks in hash table
2. **Memory Pool**: Pre-allocate objects
3. **Cache Warming**: Populate cache on startup
4. **Async Fsync**: Background sync for WAL

### Raft Optimizations

1. **Pipeline**: Send multiple AppendEntries in parallel
2. **Batch**: Combine multiple entries per RPC
3. **Fast Backup**: Optimize log conflicts resolution
4. **Read Optimization**: Read from followers when safe

### Expected Performance

| Metric | Value |
|--------|-------|
| Write Latency (P99) | < 1ms |
| Read Latency (P99) | < 0.5ms |
| Throughput | 100K+ ops/sec |
| Leader Election Time | < 300ms |
| Recovery Time (1GB) | < 5s |

## Future Enhancements

1. **Multi-Raft**: Partition data across multiple Raft groups
2. **Read Optimization**: Lease-based follower reads
3. **Membership Changes**: Dynamic cluster reconfiguration
4. **Compression**: Compress WAL and snapshots
5. **Encryption**: TLS for network communication
6. **Metrics**: Prometheus/Grafana integration
7. **Geo-Replication**: Cross-datacenter replication

## References

- [Raft Paper](https://raft.github.io/raft.pdf) - In Search of an Understandable Consensus Algorithm
- [etcd Documentation](https://etcd.io/docs/) - Production Raft implementation
- [Redis Design](https://redis.io/topics/internals) - In-memory data structure store
- [Linux epoll](https://man7.org/linux/man-pages/man7/epoll.7.html) - I/O event notification

---

**Author**: Built with ❤️ for learning distributed systems
**Date**: 2024
**Version**: 1.0

