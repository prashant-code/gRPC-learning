# Telemetry Bridge: Senior Developer gRPC & C++ Lab

Welcome to the **Telemetry Bridge** project. This repository is designed as a deep-dive learning environment for Senior Node.js developers transitioning to High-Performance Distributed Systems using **C++** and **gRPC**.

---

## 🚀 Project Overview

This project simulates a real-world IoT telemetry pipeline:
1.  **Ingestion**: A multi-threaded C++ gRPC Gateway Client simulates LoRaWAN sensors.
2.  **Processing**: A Regional C++ Server handles bidirectional streams and unary alerts with sub-millisecond latency.
3.  **Scaling Plan**: Detailed blueprints for integrating **Kafka** and **ScyllaDB** for million-event-per-second throughput.

---

## 📁 Repository Structure

### Core Source Code
-   [`telemetry.proto`](telemetry.proto): The gRPC contract and binary schema.
-   [`server.cpp`](server.cpp): The Regional Server implementation (Smart Pointers & Lifecycle).
-   [`client.cpp`](client.cpp): The Gateway Client (Multi-threading & Move Semantics).
-   [`CMakeLists.txt`](CMakeLists.txt): Automated build system and code generation.
-   [`benchmark.sh`](benchmark.sh): Performance load testing script.

### 📚 Learning Documentation (`/docs`)
We've curated a series of deep-dive guides to help you master the stack:
1.  [**Architecture Overview**](docs/architecture_overview.md): System diagrams and Linux compilation steps.
2.  [**Codespaces Quick Start**](docs/CODESPACES_GUIDE.md): How to build and run in GitHub Codespaces.
3.  [**gRPC Under the Hood**](docs/grpc_under_the_hood.md): Protobuf serialization and binary core mechanics.
4.  [**HTTP/2 Deep Dive**](docs/http2_deep_dive.md): Binary framing, multiplexing, and header compression.
5.  [**gRPC vs. Connection Pooling**](docs/grpc_vs_pooling.md): Why gRPC avoids the common Node.js pool exhaustion problems.
6.  [**Database Integration**](docs/grpc_db_integration.md): How to connect gRPC servers to PostgreSQL and the role of PgBouncer.
7.  [**Kafka Ingestion Plan**](docs/grpc_to_kafka_plan.md): Scaling the bridge with a durable streaming bus.
8.  [**Distributed Scale Architecture**](docs/distributed_telemetry_architecture.md): Blueprint for ScyllaDB + Kafka + gRPC clusters.

---

## 🛠️ Quick Start (Codespaces)

1.  **Install Dependencies**:
    ```bash
    sudo apt update && sudo apt install -y cmake build-essential libgrpc-dev libprotobuf-dev protobuf-compiler-grpc
    ```
2.  **Compile**:
    ```bash
    mkdir build && cd build && cmake .. && make -j$(nproc)
    ```
3.  **Run**:
    -   Term 1: `./server`
    -   Term 2: `./client`

---

## 💡 Key C++ Patterns Taught
-   **RAII & Smart Pointers** (`std::unique_ptr`)
-   **Move Semantics** (`std::move`) for zero-copy data transfer.
-   **Multi-threading** (`std::thread`) for parallel I/O.
-   **Binary Optimization** (`fixed32` vs `int32`).

---

Happy coding, and welcome to the world of High-Performance Systems! 🚀
