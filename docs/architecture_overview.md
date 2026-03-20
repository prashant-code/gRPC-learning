# Telemetry Bridge: Architectural Overview

This document provides a deep-dive into the **Telemetry Bridge** architecture, its data flow, and its business value in distributed IoT systems.

---

## 🏗️ System Architecture

The system follows a classic **Client-Server** model over **gRPC**. The "Bridge" acts as a data aggregator for low-power IoT devices (like LoRaWAN sensors) and pushes that data to a high-availability Regional Server.

```mermaid
sequenceDiagram
    participant Gateway as IoT Gateway (Client)
    participant Server as Regional Server
    
    Note over Gateway: Reboot/Init
    Gateway->>Server: SendAlert (Unary RPC)
    Server-->>Gateway: AlertResponse {success: true}
    
    Note over Gateway: Start Telemetry Loop
    Gateway->>Server: Open StreamSensorData (BiDi)
    
    loop Real-time Telemetry
        Gateway->>Server: SensorReading (fixed32 seq_id)
        Server-->>Gateway: ServerCommand (sampling_interval)
    end
    
    Note over Gateway: Stream Done
    Gateway->>Server: WritesDone()
    Server-->>Gateway: Finish (OK)
```

---

## 🚀 Why This Matters (The "So What")

### 1. Payload Optimization
By using `fixed32` for sequence IDs and `float` for telemetry, we minimize the binary footprint. In a Node.js/JSON environment, a reading might take **150+ bytes**. In this gRPC/C++ bridge, it's roughly **20-30 bytes**. This is a **5x-10x improvement** in network efficiency.

### 2. Thread-Safe Concurrency
The Gateway (Client) can listen to radio signals on one thread while the gRPC sender handles the telemetry on another. This avoids the "Event Loop Lag" common in Node.js when processing heavy workloads.

### 3. Memory Safety (RAII)
We use `std::unique_ptr` throughout. There is **no garbage collector**. Memory is reclaimed immediately after a stream closes, which is crucial for edge devices with very limited RAM (e.g., 64MB or 128MB).

---

## 🛠️ Linux Compilation & Testing (Codespaces)

Follow these steps to build and test the system from scratch on a Linux environment.

### 1. Install Toolchain
```bash
sudo apt update
sudo apt install -y cmake build-essential autoconf libtool pkg-config libgrpc-dev libprotobuf-dev protobuf-compiler-grpc
```

### 2. The Build Pipeline
The `CMakeLists.txt` file handles the complex task of running the `protoc` compiler to generate C++ code from your `.proto` file.

```bash
# Initialize build directory
mkdir -p build && cd build

# Generate build files and compile
cmake ..
make -j$(nproc)
```

### 3. Full System Test
Open two terminal windows:

**Terminal 1 (Server):**
```bash
# Start the server first
./server
```

**Terminal 2 (Client):**
```bash
# Run the client to see the alert and the 5-reading telemetry stream
./client
```

---

## 🔍 Detailed Data Flow

1.  **Contract Execution**: `CMake` invokes `protoc` to create `telemetry.pb.h` and `telemetry.grpc.pb.h`.
2.  **Stub Initialization**: The client creates a `Stub` (the API interface) over an insecure `Channel`.
3.  **Unary Call**: `SendAlert` is a blocking call that returns a `Status` object.
4.  **Streaming Call**: `StreamSensorData` returns a `ClientReaderWriter`. 
    -   The **Sender Thread** uses `std::move` to push data.
    -   The **Main Thread** blocks on `stream->Read()` to receive server commands.
5.  **Graceful Shutdown**: The client calls `WritesDone()`, allowing the server to finish its loop and return a final `Status::OK`.
