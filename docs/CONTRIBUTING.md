# Contributing to Distributed Key-Value Store

Thank you for your interest in contributing! This document provides guidelines for contributing to the project.

## Getting Started

1. **Fork the repository**
   ```bash
   git clone https://github.com/YOUR_USERNAME/distributed-kvstore.git
   cd distributed-kvstore
   ```

2. **Build the project**
   ```bash
   ./scripts/build.sh
   ```

3. **Run tests**
   ```bash
   cd build
   make test
   ```

## Development Workflow

### Setting Up Development Environment

Required tools:
- GCC 7+ or Clang 5+ (C++17 support)
- CMake 3.15+
- OpenSSL development libraries
- Google Test (optional, for tests)

### Code Style

We follow modern C++ best practices:

- **Naming Conventions**:
  - Classes: `PascalCase` (e.g., `RaftNode`)
  - Functions: `snake_case` (e.g., `send_request`)
  - Variables: `snake_case` (e.g., `node_id_`)
  - Constants: `UPPER_SNAKE_CASE` (e.g., `MAX_BUFFER_SIZE`)
  - Member variables: `trailing_underscore_` (e.g., `mutex_`)

- **Formatting**:
  - 4 spaces for indentation (no tabs)
  - 100 character line limit
  - K&R brace style
  - Include guards or `#pragma once`

- **Modern C++**:
  - Use smart pointers (`unique_ptr`, `shared_ptr`)
  - Use RAII for resource management
  - Prefer `std::optional` over nulls
  - Use `auto` where type is obvious
  - Use range-based for loops

### Example Code Style

```cpp
#pragma once

#include <memory>
#include <string>

namespace kvstore {

class ExampleClass {
public:
    ExampleClass(std::string name);
    ~ExampleClass() = default;
    
    bool do_something(int value);
    std::optional<std::string> get_data() const;

private:
    void internal_helper();
    
    std::string name_;
    std::unique_ptr<Helper> helper_;
    mutable std::mutex mutex_;
};

} // namespace kvstore
```

## Making Changes

### Branch Naming

- Feature: `feature/description`
- Bug fix: `bugfix/description`
- Documentation: `docs/description`

Example:
```bash
git checkout -b feature/add-compression
```

### Commit Messages

Follow the conventional commits format:

```
<type>(<scope>): <subject>

<body>

<footer>
```

Types:
- `feat`: New feature
- `fix`: Bug fix
- `docs`: Documentation only
- `style`: Formatting changes
- `refactor`: Code refactoring
- `test`: Adding tests
- `perf`: Performance improvements
- `chore`: Maintenance tasks

Example:
```
feat(raft): implement log compaction

- Add snapshot creation on interval
- Implement snapshot transfer RPC
- Add recovery from snapshot on startup

Closes #42
```

### Pull Request Process

1. **Update your fork**
   ```bash
   git remote add upstream https://github.com/ORIGINAL/distributed-kvstore.git
   git fetch upstream
   git rebase upstream/main
   ```

2. **Make your changes**
   - Write clean, well-documented code
   - Add tests for new functionality
   - Update documentation as needed

3. **Test your changes**
   ```bash
   ./scripts/build.sh
   cd build
   make test
   ./bin/kvstore_server --help  # Verify executables work
   ```

4. **Submit pull request**
   - Provide clear description of changes
   - Reference any related issues
   - Include before/after comparisons if relevant

## Testing Guidelines

### Unit Tests

Add tests in `tests/` directory:

```cpp
#include <gtest/gtest.h>
#include "your/module.h"

TEST(ModuleName, TestCase) {
    // Arrange
    Module module;
    
    // Act
    auto result = module.do_something();
    
    // Assert
    EXPECT_TRUE(result);
    EXPECT_EQ(module.get_value(), expected);
}
```

### Integration Tests

Test multi-node scenarios:

```cpp
TEST(RaftCluster, LeaderElection) {
    // Create 3-node cluster
    auto cluster = create_test_cluster(3);
    
    // Verify leader election
    wait_for_leader(cluster);
    
    // Verify only one leader
    EXPECT_EQ(count_leaders(cluster), 1);
}
```

### Performance Tests

Include benchmarks for critical paths:

```cpp
TEST(HashTable, PerformanceBenchmark) {
    HashTable ht;
    
    auto start = high_resolution_clock::now();
    
    for (int i = 0; i < 100000; i++) {
        ht.put("key" + to_string(i), "value");
    }
    
    auto duration = duration_cast<milliseconds>(
        high_resolution_clock::now() - start);
    
    EXPECT_LT(duration.count(), 100);  // < 100ms for 100K ops
}
```

## Documentation

### Code Documentation

Use clear comments for complex logic:

```cpp
// Calculate the next index to send to this follower.
// This optimizes conflict resolution by jumping back
// multiple entries when log mismatch is detected.
uint64_t calculate_next_index(uint64_t failed_index) {
    // Implementation...
}
```

### API Documentation

Document public interfaces:

```cpp
/**
 * Append an entry to the replicated log.
 * 
 * @param entry The log entry to append
 * @return true if successful, false otherwise
 * 
 * Thread-safe: Yes
 * Complexity: O(1)
 */
bool append(const LogEntry& entry);
```

### README Updates

Update README.md if adding new features or changing APIs.

## Architecture Changes

For significant architectural changes:

1. **Open an issue first** to discuss the proposed change
2. **Create design document** in `docs/design/`
3. **Get feedback** from maintainers
4. **Implement** after approval
5. **Update architecture docs** (`docs/ARCHITECTURE.md`)

## Areas for Contribution

### Good First Issues

- Add more unit tests
- Improve error messages
- Add configuration validation
- Improve logging
- Documentation improvements

### Intermediate

- Add metrics/monitoring
- Implement read-from-followers
- Add compression for WAL
- Optimize network protocol
- Add benchmarking suite

### Advanced

- Multi-Raft implementation
- Dynamic membership changes
- Geo-replication
- MVCC transactions
- Secondary indexes

## Performance Considerations

When contributing performance-critical code:

1. **Measure first**: Profile before optimizing
2. **Document trade-offs**: Explain complexity vs performance
3. **Add benchmarks**: Prove improvements with data
4. **Consider concurrency**: Thread-safety and lock contention
5. **Memory usage**: Watch for leaks and allocations

## Error Handling

Follow these patterns:

```cpp
// Return std::optional for operations that might fail
std::optional<std::string> get(const std::string& key) {
    if (!exists(key)) {
        return std::nullopt;
    }
    return data_[key];
}

// Use bool for simple success/failure
bool put(const std::string& key, const std::string& value) {
    if (key.empty()) {
        LOG_ERROR("Empty key not allowed");
        return false;
    }
    // ...
    return true;
}

// Throw exceptions for programming errors
void validate_config(const Config& config) {
    if (config.port == 0) {
        throw std::invalid_argument("Port must be non-zero");
    }
}
```

## Debugging

### Enable Debug Logging

```cpp
Logger::instance().set_level(LogLevel::DEBUG);
```

### Use GDB

```bash
gdb ./build/bin/kvstore_server
(gdb) break RaftNode::start_election
(gdb) run --node-id 1 --port 5001
```

### Memory Debugging

```bash
# Build with AddressSanitizer
cmake -DCMAKE_BUILD_TYPE=Debug ..
make

# Run with sanitizer
./bin/kvstore_server
```

## Questions?

- Open an issue for general questions
- Tag maintainers for specific questions
- Join our discussions on GitHub

## Code of Conduct

Be respectful and constructive. We're all here to learn and improve!

---

Thank you for contributing! 🎉

