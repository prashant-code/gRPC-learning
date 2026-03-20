#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <chrono>

#include <grpcpp/grpcpp.h>

// Generated from telemetry.proto
#include "telemetry.grpc.pb.h"

using grpc::Channel;
using grpc::ClientContext;
using grpc::Status;
using grpc::ClientReaderWriter;

using telemetry::TelemetryBridge;
using telemetry::AlertRequest;
using telemetry::AlertResponse;
using telemetry::SensorReading;
using telemetry::ServerCommand;

class TelemetryClient {
public:
  // Node.js vs. C++:
  // In Node, you pass the URI to 'new TelemetryBridge(uri, credentials)'.
  // In C++, the 'Channel' is an abstraction that handles connection pooling,
  // retries, and load balancing. The 'Stub' is your API gateway.
  TelemetryClient(std::shared_ptr<Channel> channel)
      : stub_(TelemetryBridge::NewStub(channel)) {}

  // Unary RPC: Simulate a gateway alert
  void SendAlert(const std::string& device_id, const std::string& message) {
    AlertRequest request;
    request.set_device_id(device_id);
    request.set_message(message);
    request.set_alert_level(1); // Warning

    AlertResponse response;
    ClientContext context;

    // Blocking RPC call
    Status status = stub_->SendAlert(&context, request, &response);

    if (status.ok()) {
      std::cout << "[CLIENT] Alert sent! Success: " << response.success() << std::endl;
    } else {
      std::cout << "[CLIENT] Alert failed: " << status.error_message() << std::endl;
    }
  }

  // Bidirectional Stream: Simulation loop
  void StartTelemetryStream(const std::string& device_id) {
    ClientContext context;
    // Handshake: Opens the BiDi stream.
    auto stream = stub_->StreamSensorData(&context);

    // Node.js vs. C++ Concurrency:
    // In Node.js, sending data is asynchronous via the Event Loop.
    // In C++, we use 'std::thread' to handle the stream logic in parallel 
    // with other gateway tasks (like Radio Listening).
    std::thread sender([this, &stream, &device_id]() {
      for (uint32_t i = 1; i <= 5; ++i) {
        SensorReading reading;
        reading.set_device_id(device_id);
        reading.set_temperature(24.0f + (rand() % 10) / 10.0f);
        reading.set_humidity(45.0f + (rand() % 5));
        reading.set_sequence_id(i);

        // Move Semantics (std::move):
        // 'std::move' signals the compiler to "transfer ownership" of the data
        // rather than copying it. For large sensor payloads, this avoids 
        // expensive memory allocation and buffer copies.
        std::cout << "[CLIENT] Sending Reading #" << i << " (Using std::move)" << std::endl;
        stream->Write(std::move(reading));
        
        std::this_thread::sleep_for(std::chrono::milliseconds(800));
      }
      stream->WritesDone(); // Close our half of the stream
    });

    // Receiver loop: Processes commands from the Regional Server
    ServerCommand command;
    while (stream->Read(&command)) {
      std::cout << "[CLIENT] Command Received: " << command.command() 
                << " (Interval: " << command.sampling_interval_ms() << "ms)" << std::endl;
    }

    sender.join(); // Wait for the sender thread to finish
    Status status = stream->Finish();
    if (!status.ok()) {
      std::cout << "[CLIENT] Stream failed: " << status.error_message() << std::endl;
    }
  }

private:
  std::unique_ptr<TelemetryBridge::Stub> stub_;
};

int main(int argc, char** argv) {
  // Use 'grpc::CreateChannel' to connect. Insecure for dev/lab use.
  TelemetryClient client(grpc::CreateChannel("localhost:50051", grpc::InsecureChannelCredentials()));

  std::cout << "--- Gateway LoRaWAN Simulated Start ---" << std::endl;
  
  // 1. Initial Alert (Unary)
  client.SendAlert("GW-ALPHA-01", "Gateway rebooted successfully");

  // 2. Start Bidirectional Stream
  client.StartTelemetryStream("GW-ALPHA-01");

  std::cout << "--- Gateway Simulation Finished ---" << std::endl;
  return 0;
}
