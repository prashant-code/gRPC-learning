cmake_minimum_required(VERSION 3.10)
project(TelemetryBridge CXX)

# Standard C++17 or 20 is recommended for modern gRPC patterns
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# -----------------------------------------------------------------------------
# Dependency Management
# -----------------------------------------------------------------------------

# Find gRPC and Protobuf
# These are the standard CMake modules provided by gRPC/Protobuf installations.
find_package(gRPC CONFIG REQUIRED)
find_package(Protobuf CONFIG REQUIRED)

# -----------------------------------------------------------------------------
# Protobuf Code Generation Automation
# -----------------------------------------------------------------------------

# In Node.js, you'd use '@grpc/proto-loader'.
# Here, we use CMake to call 'protoc' during the BUILD step, not at RUNTIME.
# This ensures that our C++ code has static type definitions for our messages.

set(TELEMETRY_PROTO "telemetry.proto")
get_filename_component(PROTO_ABS "${TELEMETRY_PROTO}" ABSOLUTE)
get_filename_component(PROTO_PATH "${PROTO_ABS}" PATH)

# Generated files locations
set(PROTO_SRC "${CMAKE_CURRENT_BINARY_DIR}/telemetry.pb.cc")
set(PROTO_HDR "${CMAKE_CURRENT_BINARY_DIR}/telemetry.pb.h")
set(GRPC_SRC "${CMAKE_CURRENT_BINARY_DIR}/telemetry.grpc.pb.cc")
set(GRPC_HDR "${CMAKE_CURRENT_BINARY_DIR}/telemetry.grpc.pb.h")

# Custom command to run protoc
add_custom_command(
    OUTPUT "${PROTO_SRC}" "${PROTO_HDR}" "${GRPC_SRC}" "${GRPC_HDR}"
    COMMAND protobuf::protoc
    ARGS --cpp_out "${CMAKE_CURRENT_BINARY_DIR}"
         --grpc_out "${CMAKE_CURRENT_BINARY_DIR}"
         --plugin=protoc-gen-grpc=$<TARGET_FILE:gRPC::grpc_cpp_plugin>
         -I "${PROTO_PATH}"
         "${PROTO_ABS}"
    DEPENDS "${PROTO_ABS}"
)

# Create a library target for the generated code
# 'target_link_libraries' handles the include directories and linker flags.
add_library(telemetry_proto_lib "${PROTO_SRC}" "${GRPC_SRC}")
target_link_libraries(telemetry_proto_lib 
    PUBLIC 
    gRPC::grpc++ 
    protobuf::libprotobuf
)
target_include_directories(telemetry_proto_lib PUBLIC "${CMAKE_CURRENT_BINARY_DIR}")

# -----------------------------------------------------------------------------
# Executables
# -----------------------------------------------------------------------------

# Server
add_executable(server server.cpp)
target_link_libraries(server telemetry_proto_lib)

# Client
add_executable(client client.cpp)
target_link_libraries(client telemetry_proto_lib)

# Node.js vs. C++ Callout:
# In Node.js, libraries are shared via 'node_modules'.
# In C++, 'target_link_libraries' tells the linker to resolve symbols from gRPC
# and our generated proto library into the final binary. 
# This is "Static Linking" (or dynamic if .so/.dll) done at compile time.
