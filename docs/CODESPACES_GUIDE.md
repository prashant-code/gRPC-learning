# GitHub Codespaces: Quick Start Guide

This guide provides the exact steps to compile, run, and benchmark your **Telemetry Bridge** in a Linux-based GitHub Codespace.

---

## 🏗️ 1. Install Dependencies
Run this in your Codespace terminal to install the C++ compiler, gRPC, and Protobuf.

```bash
sudo apt update
sudo apt install -y cmake build-essential autoconf libtool pkg-config libgrpc-dev libprotobuf-dev protobuf-compiler-grpc
```

---

## 🛠️ 2. Build the Project
Our `CMakeLists.txt` handles the Protobuf code generation automatically.

```bash
# 1. Create a build directory
mkdir -p build && cd build

# 2. Generate the build system
cmake ..

# 3. Compile the server and client
make -j$(nproc)
```

---

## 🚀 3. Run the Bridge
You will need two terminal windows open.

### Terminal 1: Start the Regional Server
```bash
# From the /build directory
./server
```

### Terminal 2: Start the Gateway Client
```bash
# From the /build directory
./client
```

---

## 📊 4. Run the Performance Benchmark
In a **third terminal**, you can measure the raw speed of your server.

```bash
# From the project root directory
chmod +x benchmark.sh
./benchmark.sh
```

---

## 🔍 5. What to look for
-   **Terminal 1**: You should see "Received Alert" and then a stream of "Telemetry: Temp=... Humidity=..."
-   **Terminal 2**: You should see "Sending Reading #1 (Using std::move)" and then "Command Received: STAY_ACTIVE".
-   **Benchmark**: Look for the **Requests per second** and **Latency** metrics. You should see sub-millisecond p95 latency.

> [!TIP]
> **Pro Tip**: If you want to use **Kafka** or **ScyllaDB** later, you can start them in your Codespace using Docker Compose:
> `docker-compose up -d` (once you add a docker-compose.yml file).
