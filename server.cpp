#include <iostream>
#include <memory>
#include <string>
#include <grpcpp/grpcpp.h>

// Generated from telemetry.proto
#include "telemetry.grpc.pb.h"

using grpc::Server;
using grpc::ServerBuilder;
using grpc::ServerContext;
using grpc::Status;
using grpc::ServerReaderWriter;

using telemetry::TelemetryBridge;
using telemetry::AlertRequest;
using telemetry::AlertResponse;
using telemetry::SensorReading;
using telemetry::ServerCommand;

// Regional Server Implementation
class TelemetryServiceImpl final : public TelemetryBridge::Service {

  // Unary RPC: Handle simple alerts
  Status SendAlert(ServerContext* context, const AlertRequest* request,
                  AlertResponse* response) override {
    std::cout << "[SERVER] Received Alert from " << request->device_id() 
              << ": " << request->message() << " (Level: " << request->alert_level() << ")" << std::endl;
    
    response->set_success(true);
    response->set_timestamp("2026-03-20T17:35:00Z"); // Simplified timestamp
    
    return Status::OK;
  }

  // Bidirectional Streaming RPC: Continuous Telemetry
  Status StreamSensorData(ServerContext* context, 
                         ServerReaderWriter<ServerCommand, SensorReading>* stream) override {
    
    SensorReading reading;
    // The server "listens" by calling 'stream->Read()'. 
    // This is a blocking call that returns false when the stream closes.
    while (stream->Read(&reading)) {
      std::cout << "[SERVER] Telemetry: Temp=" << reading.temperature() 
                << "°C, Humidity=" << reading.humidity() << "% (Seq: " << reading.sequence_id() << ")" << std::endl;

      // Send a command back to the client
      ServerCommand command;
      command.set_command("STAY_ACTIVE");
      command.set_sampling_interval_ms(1000);
      
      // Node.js vs. C++:
      // In Node, you'd do 'stream.write(command)'. 
      // In C++, the 'stream' object manages the buffer and sequence logic.
      stream->Write(command);
    }
    
    std::cout << "[SERVER] Stream closed by client." << std::endl;
    return Status::OK;
  }
};

void RunServer() {
  std::string server_address("0.0.0.0:50051");
  
  // Smart Pointers (std::unique_ptr):
  // Unlike Node.js Garbage Collection, C++ uses RAII (Resource Acquisition Is Initialization).
  // 'std::unique_ptr' ensures that the service and server objects are deleted 
  // automatically when 'RunServer' exits, preventing memory leaks.
  auto service = std::make_unique<TelemetryServiceImpl>();

  ServerBuilder builder;
  // Listen on the given address without any authentication mechanism.
  builder.AddListeningPort(server_address, grpc::InsecureServerCredentials());
  
  // Register the service implementation
  builder.RegisterService(service.get());

  // Life-cycle of a gRPC Server:
  // 1. Build and Start: The server binds to the port and starts an internal 
  //    event loop (CompletionQueue) to listen for incoming RPCs.
  // 2. Wait: The 'Wait()' call blocks the main thread.
  // 3. Memory Management: When a stream closes, gRPC cleans up the Context 
  //    and Stream objects automatically.
  std::unique_ptr<Server> server(builder.BuildAndStart());
  std::cout << "Server listening on " << server_address << std::endl;

  server->Wait();
}

int main(int argc, char** argv) {
  RunServer();
  return 0;
}
