# Build Instructions

Complete guide to building and running the Distributed Key-Value Store.

## Prerequisites

### Ubuntu/Debian
```bash
sudo apt-get update
sudo apt-get install -y \
    build-essential \
    cmake \
    libssl-dev \
    pkg-config \
    git
```

### Optional (for tests)
```bash
sudo apt-get install -y libgtest-dev
cd /usr/src/gtest
sudo cmake CMakeLists.txt
sudo make
sudo cp lib/*.a /usr/lib
```

### Arch Linux
```bash
sudo pacman -S base-devel cmake openssl git
```

### macOS
```bash
brew install cmake openssl
```

## Build Steps

### 1. Quick Build (Recommended)

```bash
cd distributed-kvstore
./scripts/build.sh
```

This script will:
- Create `build/` directory
- Run CMake configuration
- Compile all targets
- Build executables and libraries

### 2. Manual Build

```bash
mkdir -p build
cd build

# Configure
cmake .. \
    -DCMAKE_BUILD_TYPE=Release \
    -DBUILD_TESTS=ON \
    -DBUILD_EXAMPLES=ON

# Build
make -j$(nproc)

# Verify
ls bin/
# Should show: kvstore_server, kvstore_cli, simple_client, benchmark, multi_client
```

### 3. Debug Build

```bash
mkdir -p build-debug
cd build-debug

cmake .. \
    -DCMAKE_BUILD_TYPE=Debug \
    -DCMAKE_CXX_FLAGS="-g -O0 -fsanitize=address"

make -j$(nproc)
```

## Build Options

| Option | Default | Description |
|--------|---------|-------------|
| `CMAKE_BUILD_TYPE` | Release | Build type (Release/Debug) |
| `BUILD_TESTS` | ON | Build unit tests |
| `BUILD_EXAMPLES` | ON | Build example programs |
| `BUILD_BENCHMARKS` | ON | Build benchmarks |

Example:
```bash
cmake .. \
    -DCMAKE_BUILD_TYPE=Release \
    -DBUILD_TESTS=OFF \
    -DBUILD_EXAMPLES=ON
```

## Build Output

After successful build:

```
build/
├── bin/
│   ├── kvstore_server      # Main server executable
│   ├── kvstore_cli         # CLI client
│   ├── simple_client       # Example client
│   ├── benchmark           # Performance tests
│   └── multi_client        # Concurrent test
├── lib/
│   ├── libkvstore_common.a
│   ├── libkvstore_network.a
│   ├── libkvstore_raft.a
│   ├── libkvstore_storage.a
│   └── libkvstore_cache.a
└── ...
```

## Running Tests

```bash
cd build
ctest -V

# Or run individual test suites
./bin/storage_tests
./bin/network_tests
```

## Common Build Issues

### Issue: CMake not found
```bash
# Install CMake
sudo apt-get install cmake

# Or use snap
sudo snap install cmake --classic
```

### Issue: OpenSSL not found
```bash
# Install OpenSSL development libraries
sudo apt-get install libssl-dev

# Verify installation
pkg-config --modversion openssl
```

### Issue: C++17 not supported
```bash
# Check compiler version
g++ --version  # Should be 7.0+
clang++ --version  # Should be 5.0+

# Update if necessary
sudo apt-get install g++-9
export CXX=g++-9
```

### Issue: Build fails with linking errors
```bash
# Clean and rebuild
rm -rf build
./scripts/build.sh
```

### Issue: Permission denied on scripts
```bash
# Make scripts executable
chmod +x scripts/*.sh
```

## Verifying the Build

```bash
# Test server
./build/bin/kvstore_server --help

# Test CLI
./build/bin/kvstore_cli localhost 5001 ping

# Run simple example
./build/bin/simple_client --help
```

## Installation (Optional)

```bash
cd build
sudo make install

# Binaries will be installed to /usr/local/bin/
which kvstore_server
```

## Cross-Compilation (Advanced)

For ARM:
```bash
cmake .. \
    -DCMAKE_TOOLCHAIN_FILE=../cmake/arm-toolchain.cmake \
    -DCMAKE_BUILD_TYPE=Release

make -j$(nproc)
```

## Docker Build (Alternative)

```bash
# Create Dockerfile
cat > Dockerfile <<EOF
FROM ubuntu:22.04

RUN apt-get update && apt-get install -y \\
    build-essential cmake libssl-dev git

WORKDIR /app
COPY . .

RUN ./scripts/build.sh

EXPOSE 5001
CMD ["./build/bin/kvstore_server", "--node-id", "1", "--port", "5001"]
EOF

# Build image
docker build -t kvstore .

# Run container
docker run -p 5001:5001 kvstore
```

## Next Steps

After successful build:

1. **Start a cluster**: `./scripts/start_cluster.sh 3`
2. **Run the demo**: `./scripts/demo.sh`
3. **Read the docs**: See `README.md` and `QUICKSTART.md`
4. **Write code**: Check `examples/` for usage patterns

## Support

If you encounter issues:

1. Check this document for common problems
2. Review CMake output for specific errors
3. Check `build/CMakeFiles/CMakeError.log`
4. Open an issue on GitHub with build logs

---

Happy Building! 🔨

