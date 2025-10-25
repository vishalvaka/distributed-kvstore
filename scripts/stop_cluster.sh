#!/bin/bash

# Stop all cluster nodes

echo "======================================"
echo "  Stopping Distributed KV Store Cluster"
echo "======================================"

if [ ! -d "logs" ]; then
    echo "No cluster appears to be running (logs directory not found)"
    exit 0
fi

for pidfile in logs/node_*.pid; do
    if [ -f "$pidfile" ]; then
        node_name=$(basename "$pidfile" .pid)
        pid=$(cat "$pidfile")
        
        if kill -0 "$pid" 2>/dev/null; then
            echo "Stopping $node_name (PID: $pid)..."
            kill "$pid"
            
            # Wait for process to die
            timeout=5
            while kill -0 "$pid" 2>/dev/null && [ $timeout -gt 0 ]; do
                sleep 0.5
                timeout=$((timeout - 1))
            done
            
            if kill -0 "$pid" 2>/dev/null; then
                echo "  Force killing $node_name..."
                kill -9 "$pid"
            fi
        else
            echo "$node_name was not running (stale PID file)"
        fi
        
        rm -f "$pidfile"
    fi
done

echo ""
echo "All nodes stopped"
echo ""

