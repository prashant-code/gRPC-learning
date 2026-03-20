#!/bin/bash

# Telemetry Bridge Performance Benchmark Script
# ----------------------------------------------
# This script uses 'ghz', a high-performance gRPC load testing tool.
# In Node.js, you'd use 'autocannon'; in gRPC, 'ghz' is the gold standard.

# 1. Check if ghz is installed
if ! command -v ghz &> /dev/null
then
    echo "[INFO] ghz not found. Installing now..."
    # Download the latest binary for Linux (Codespaces)
    wget https://github.com/bojand/ghz/releases/download/v0.120.0/ghz-linux-x86_64.tar.gz
    tar -xf ghz-linux-x86_64.tar.gz
    sudo mv ghz /usr/local/bin/
    rm ghz-linux-x86_64.tar.gz
fi

echo "--- Starting Performance Benchmark ---"
echo "Target: localhost:50051 (Regional Server)"
echo "Test: Unary RPC (SendAlert)"
echo "Load: 200 concurrent workers, 10,000 total requests"
echo "----------------------------------------"

# Run the benchmark
# -c: concurrency (number of workers)
# -n: total number of requests
# --proto: path to our contract
# --call: the service.method we are testing
# -d: the JSON data payload
ghz --insecure \
    --proto ./telemetry.proto \
    --call telemetry.TelemetryBridge.SendAlert \
    -d '{"device_id": "BENCH-GW-01", "message": "High frequency test alert", "alert_level": 1}' \
    -c 200 \
    -n 10000 \
    localhost:50051

echo "----------------------------------------"
echo "Benchmark Finished."
