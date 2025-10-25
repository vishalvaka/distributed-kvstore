#!/bin/bash

# Run a complete demonstration of the distributed KV store

set -e

BUILD_DIR="./build"
CLI="$BUILD_DIR/bin/kvstore_cli"
PORT=5001

echo "========================================"
echo "  Distributed KV Store - Demo Script"
echo "========================================"
echo ""

# Check if cluster is running
if ! nc -z localhost $PORT 2>/dev/null; then
    echo "Error: No server detected on port $PORT"
    echo "Please start the cluster first:"
    echo "  ./scripts/start_cluster.sh 3"
    exit 1
fi

echo "Connected to server on localhost:$PORT"
echo ""

# Wait for server to be ready
sleep 2

echo "=== Demo 1: Basic Operations ==="
echo ""

echo "1. Storing user data..."
$CLI localhost $PORT put user:1001 "John Doe"
$CLI localhost $PORT put user:1002 "Jane Smith"
$CLI localhost $PORT put user:1003 "Bob Wilson"
echo "   ✓ 3 users stored"
echo ""

echo "2. Retrieving user data..."
echo -n "   user:1001 = "
$CLI localhost $PORT get user:1001
echo -n "   user:1002 = "
$CLI localhost $PORT get user:1002
echo -n "   user:1003 = "
$CLI localhost $PORT get user:1003
echo ""

echo "3. Updating a user..."
$CLI localhost $PORT put user:1002 "Jane Doe (Updated)"
echo -n "   user:1002 = "
$CLI localhost $PORT get user:1002
echo ""

echo "4. Deleting a user..."
$CLI localhost $PORT delete user:1003 && echo "   ✓ user:1003 deleted" || echo "   ✗ Delete failed"
echo -n "   Verify (should fail): "
$CLI localhost $PORT get user:1003 2>&1 || echo "✓ Not found as expected"
echo ""

echo "=== Demo 2: E-Commerce Scenario ==="
echo ""

echo "1. Adding products to catalog..."
$CLI localhost $PORT put product:laptop "MacBook Pro - \$2499"
$CLI localhost $PORT put product:mouse "Logitech MX Master - \$99"
$CLI localhost $PORT put product:keyboard "Mechanical Keyboard - \$149"
$CLI localhost $PORT put product:monitor "4K Display - \$699"
echo "   ✓ 4 products added"
echo ""

echo "2. Creating orders..."
$CLI localhost $PORT put order:1001 "laptop,mouse - Total: \$2598"
$CLI localhost $PORT put order:1002 "keyboard,monitor - Total: \$848"
echo "   ✓ 2 orders created"
echo ""

echo "3. Checking inventory..."
echo -n "   Laptop: "
$CLI localhost $PORT get product:laptop
echo -n "   Mouse: "
$CLI localhost $PORT get product:mouse
echo ""

echo "4. Order status..."
echo -n "   Order #1001: "
$CLI localhost $PORT get order:1001
echo -n "   Order #1002: "
$CLI localhost $PORT get order:1002
echo ""

echo "=== Demo 3: Session Management ==="
echo ""

echo "1. Creating user sessions..."
$CLI localhost $PORT put session:abc123 "user:1001|expires:2024-12-31"
$CLI localhost $PORT put session:def456 "user:1002|expires:2024-12-31"
$CLI localhost $PORT put session:ghi789 "user:1004|expires:2024-12-31"
echo "   ✓ 3 sessions created"
echo ""

echo "2. Validating sessions..."
echo -n "   Session abc123: "
$CLI localhost $PORT get session:abc123
echo -n "   Session def456: "
$CLI localhost $PORT get session:def456
echo ""

echo "3. Invalidating a session (logout)..."
$CLI localhost $PORT delete session:abc123
echo "   ✓ Session abc123 invalidated"
echo ""

echo "=== Demo 4: High Volume Test ==="
echo ""

echo "1. Inserting 100 key-value pairs..."
for i in {1..100}; do
    $CLI localhost $PORT put "test:key$i" "value$i" > /dev/null
done
echo "   ✓ 100 pairs inserted"
echo ""

echo "2. Random reads (10 samples)..."
for i in {5,15,25,35,45,55,65,75,85,95}; do
    echo -n "   test:key$i = "
    $CLI localhost $PORT get "test:key$i"
done
echo ""

echo "========================================"
echo "  Demo completed successfully!"
echo "========================================"
echo ""
echo "Try the performance benchmark:"
echo "  $BUILD_DIR/bin/benchmark localhost $PORT 10000"
echo ""
echo "Or the simple client example:"
echo "  $BUILD_DIR/bin/simple_client localhost $PORT"
echo ""

