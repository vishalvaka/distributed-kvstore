#!/bin/bash

# Build the distributed KV store project

set -e

echo "======================================"
echo "  Building Distributed KV Store"
echo "======================================"
echo ""

# Remove old build directory with permission issues if it exists
if [ -d "build" ] && [ ! -w "build/CMakeFiles" ] 2>/dev/null; then
    echo "Removing old build directory with permission issues..."
    sudo rm -rf build 2>/dev/null || rm -rf build 2>/dev/null || true
fi

# Create build directory
if [ ! -d "build" ]; then
    echo "Creating build directory..."
    mkdir -p build
fi

cd build

# Run CMake
echo "Running CMake..."
cmake .. \
    -DCMAKE_BUILD_TYPE=Release \
    -DBUILD_TESTS=OFF \
    -DBUILD_EXAMPLES=OFF

echo ""
echo "Building project..."
make -j$(nproc)

echo ""
echo "======================================"
echo "  Build completed successfully!"
echo "======================================"
echo ""
echo "Binaries are in: build/bin/"
echo "  - kvstore_server"
echo "  - kvstore_cli"
echo ""
echo "To start a cluster:"
echo "  ./scripts/start_cluster.sh 3"
echo ""
echo "To run the demo:"
echo "  ./scripts/demo.sh"
echo ""

