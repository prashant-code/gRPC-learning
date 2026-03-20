# Kafka Integration Plan: Telemetry Ingestion Pipeline

To scale your Telemetry Bridge, the best pattern is to move data from the gRPC server into a **Kafka Cluster**. This decouples your ingestion (gRPC) from your processing (Postgres, Analytics, AI).

---

## 🏗️ Architecture: The Ingestion Pipeline

```mermaid
graph LR
    GW[IoT Gateway] -- "gRPC Stream" --> SRV[C++ Regional Server]
    SRV -- "Kafka Producer" --> K[Kafka Topic: telemetry_raw]
    K --> P1[DB Consumer]
    K --> P2[Real-time Analytics]
    K --> P3[Alert Service]
    
    P1 --> DB[(PostgreSQL)]
```

### 1. Why use Kafka here?
-   **Durability**: If your database goes down, Kafka stores the messages for you.
-   **Scalability**: You can have 100 consumers reading from Kafka in parallel without slowing down the gRPC server.
-   **Loose Coupling**: Your C++ server only cares about pushing to Kafka. It doesn't need to know about the Database or the Analytics engine.

---

## 🛠️ Implementation Strategy (C++)

In Node.js, you'd use `kafkajs`. In C++, the gold standard is **`librdkafka`** (which powers almost all other language drivers).

### 1. The Producer Pattern
You initialize a single `RdKafka::Producer` object when the server starts. This producer is thread-safe and highly optimized.

### 2. Async Dispatch
Inside your gRPC stream loop:
1.  Receive the `SensorReading`.
2.  Serialize it (as a Protobuf byte array).
3.  Call `producer->produce()`. This is **Asynchronous**. The gRPC thread doesn't wait; it immediately goes back to listen for the next sensor reading.

```cpp
// --- Conceptual C++ Kafka Producer logic ---
while (stream->Read(&reading)) {
    std::string payload;
    reading.SerializeToString(&payload); // Binary serialization

    // Asynchronously push to Kafka
    producer->produce(
        "telemetry_raw", RdKafka::Topic::PARTITION_UA,
        RdKafka::Producer::RK_MSG_COPY,
        const_cast<char*>(payload.data()), payload.size(),
        NULL, NULL, 0, NULL
    );
}
```

---

## 🚦 Node.js vs. C++ Concurrency in Kafka

| Feature | Node.js (kafkajs) | C++ (librdkafka) |
| :--- | :--- | :--- |
| **Throughput** | High (using Event Loop) | **Extreme** (Native memory speed) |
| **Concurrency** | Single-threaded callbacks | **Multi-threaded Polling**. The producer has its own internal threads for queuing and sending. |
| **Serialisation** | JSON.stringify() (Slow) | **Protobuf Binary** (Blazingly Fast) |

---

## 📋 Next Steps for Integration
1.  **Install `librdkafka`**: `sudo apt install librdkafka-dev`
2.  **Update `CMakeLists.txt`**: Link your server against `rdkafka++`.
3.  **Implement Produce Loop**: Add the Kafka Producer logic inside the gRPC `StreamSensorData` method.

> [!TIP]
> **Pro Tip**: Use the **Protobuf Binary** format even inside Kafka. Don't convert to JSON! This keeps your entire pipeline (Gateway -> Server -> Kafka) running on optimized binary buffers.
