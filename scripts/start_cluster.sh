#!/bin/bash

# Start a local cluster of distributed KV store nodes

set -e

NUM_NODES=${1:-3}
BASE_PORT=5001
BUILD_DIR="./build"

echo "======================================"
echo "  Starting Distributed KV Store Cluster"
echo "======================================"
echo "Number of nodes: $NUM_NODES"
echo "Base port: $BASE_PORT"
echo ""

# Check if server binary exists
if [ ! -f "$BUILD_DIR/bin/kvstore_server" ]; then
    echo "Error: kvstore_server not found in $BUILD_DIR/bin/"
    echo "Please build the project first:"
    echo "  mkdir -p build && cd build"
    echo "  cmake .."
    echo "  make -j\$(nproc)"
    exit 1
fi

# Create data directories
echo "Creating data directories..."
for i in $(seq 1 $NUM_NODES); do
    mkdir -p "./data/node_$i/wal"
    mkdir -p "./data/node_$i/snapshots"
done

# Build peer list
PEERS=""
for i in $(seq 1 $NUM_NODES); do
    port=$((BASE_PORT + i - 1))
    if [ -n "$PEERS" ]; then
        PEERS="$PEERS,$i:localhost:$port"
    else
        PEERS="$i:localhost:$port"
    fi
done

echo "Peer list: $PEERS"
echo ""

# Create log directory
mkdir -p logs

# Start each node
echo "Starting nodes..."
for i in $(seq 1 $NUM_NODES); do
    port=$((BASE_PORT + i - 1))
    echo "  Starting node $i on port $port..."
    
    $BUILD_DIR/bin/kvstore_server \
        --node-id $i \
        --host 0.0.0.0 \
        --port $port \
        --peers $PEERS \
        > logs/node_$i.log 2>&1 &
    
    echo $! > logs/node_$i.pid
    echo "    PID: $(cat logs/node_$i.pid)"
done

echo ""
echo "======================================"
echo "Cluster started successfully!"
echo "======================================"
echo ""
echo "Node endpoints:"
for i in $(seq 1 $NUM_NODES); do
    port=$((BASE_PORT + i - 1))
    echo "  Node $i: localhost:$port"
done
echo ""
echo "To stop the cluster, run:"
echo "  ./scripts/stop_cluster.sh"
echo ""
echo "To view logs:"
for i in $(seq 1 $NUM_NODES); do
    echo "  tail -f logs/node_$i.log"
done
echo ""

