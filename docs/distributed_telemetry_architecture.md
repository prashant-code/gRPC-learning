# Distributed Telemetry Architecture: ScyllaDB, Kafka & Scaling

This document outlines the **"Gold Standard"** for high-throughput IoT telemetry. By combining **gRPC**, **Kafka**, and **ScyllaDB**, you create a system that can handle millions of events per second.

---

## 🏗️ The Distributed Architecture

```mermaid
graph TD
    subgraph "Ingestion Layer (Scalable)"
        G1[Gateway 1] --> LB[gRPC Load Balancer]
        G2[Gateway 2] --> LB
        LB --> S1[gRPC Server A]
        LB --> S2[gRPC Server B]
    end

    subgraph "Streaming Layer (Durable)"
        S1 --> K[Kafka Cluster]
        S2 --> K
    end

    subgraph "Persistence Layer (High-Throughput)"
        K --> C1[Kafka Consumer Worker]
        C1 --> SC[ScyllaDB Cluster]
    end
```

---

## 💡 Why ScyllaDB for this project?

As a C++ enthusiast, you'll love **ScyllaDB**. It is a drop-in replacement for Cassandra, but rewritten from scratch in **C++** using the **Seastar** engine.

-   **High Throughput**: It can handle millions of writes/sec on a single node.
-   **No Garbage Collection**: Unlike Java-based Cassandra, it uses C++ for predictable, ultra-low latency.
-   **Sharded-per-Core**: It assigns each database shard to a physical CPU core, perfectly matching the multi-threaded power of your gRPC server.

---

## 🚀 How to Scale Each Layer

### 1. Scaling Ingestion (gRPC)
When one server fills up, you simply spin up another gRPC instance. Use a **gRPC Load Balancer** (like NGINX or Envoy) to distribute the traffic. Since gRPC uses HTTP/2, your load balancer needs to support "L7 (Request-level) Balancing."

### 2. Scaling Streaming (Kafka)
In Kafka, you scale using **Partitions**.
-   If you have 1,000,000 sensor readings, you can divide them into 10 partitions.
-   10 separate consumer threads can read from these partitions in parallel, meaning your processing never falls behind.

### 3. Scaling Storage (ScyllaDB)
ScyllaDB is **"Linearly Scalable."** 
-   If 3 nodes give you 100k writes/sec, 6 nodes will give you 200k writes/sec. 
-   You just add nodes to the cluster, and the data automatically redistributes itself.

---

## 💾 Implementation Samples: The "Big Data" Glue

### 1. ScyllaDB Schema (CQL)
Designed for high-speed writes. We use **Time-Series Partitioning** to ensure your queries are lightning fast.

```sql
CREATE KEYSPACE telemetry WITH replication = {'class': 'NetworkTopologyStrategy', 'replication_factor': 3};

CREATE TABLE telemetry.sensor_data (
    device_id text,
    reading_day date,
    timestamp timestamp,
    temperature float,
    humidity float,
    -- Partition by device and day to keep partitions small and fast
    PRIMARY KEY ((device_id, reading_day), timestamp)
) WITH CLUSTERING ORDER BY (timestamp DESC);
```

### 2. The Kafka-to-Scylla Consumer (C++)
This is the service that sits between your Kafka stream and ScyllaDB. 

```cpp
// --- KafkaConsumer.cpp ---
void OnMessageReceived(RdKafka::Message& message) {
    // 1. Unpack binary Protobuf from Kafka
    telemetry::SensorReading reading;
    reading.ParseFromArray(message.payload(), message.len());

    // 2. Prepare ScyllaDB Insert (using C++ Driver)
    CassStatement* statement = cass_statement_new(
        "INSERT INTO telemetry.sensor_data (device_id, reading_day, timestamp, temperature, humidity) 
         VALUES (?, ?, ?, ?, ?)", 5);

    cass_statement_bind_string(statement, 0, reading.device_id().c_str());
    cass_statement_bind_int32(statement, 1, GetCurrentDay()); // Utility helper
    cass_statement_bind_int64(statement, 2, GetCurrentTimestamp());
    cass_statement_bind_float(statement, 3, reading.temperature());
    cass_statement_bind_float(statement, 4, reading.humidity());

    // 3. Execute Asynchronously (Non-blocking)
    cass_session_execute(session, statement);
    cass_statement_free(statement);
}
```

---

## 📊 The "Full Stack" Real-World Flow

1.  **Gateway**: Sends 1000 binary sensor readings via **gRPC Stream**.
2.  **gRPC Server**: Receives them in C++ memory, formats them into a Kafka packet.
3.  **Kafka**: Holds the data for **Durability**. Even if ScyllaDB is rebooting, your data is safe in Kafka.
4.  **Consumer**: A separate C++ service reads from Kafka and performs an "UPSERT" into **ScyllaDB**.
5.  **Analytics**: Your UI queries ScyllaDB for real-time dashboards.

### Summary for your Senior Transition:
In the Node.js world, scaling often means "More RAM and more instances." 
In this **C++/Distributed** world, scaling means **"Core-Alignment and Partitioning."** You are squeezing every bit of power out of the physical hardware.

> [!IMPORTANT]
> This architecture is **Distributed by Design**. There is no single point of failure. If any server, node, or gateway crashes, the system keeps running.
