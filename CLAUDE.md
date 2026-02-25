# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Repository Overview

This is a cross-platform C++ HTTP client library designed for multi-platform applications including Windows, macOS, Linux, Android, iOS, and HarmonyOS. The library provides a unified interface for network operations with platform-specific bindings.

## Architecture

### Core Components
- `network_client.h/cpp`: Main library implementation with network client, request/response models, and interceptors
- `src/`: Organized by functionality (config, core, interceptors, models, storage, transport, utils)
- `unified_network_interface.h/cpp`: C-compatible interface for cross-platform bindings
- `jni_wrapper.cpp`: Android JNI binding implementation
- `objc_wrapper.mm`: iOS Objective-C++ wrapper

### Key Features
- HTTP/HTTPS protocol support with multiple methods (GET, POST, PUT, DELETE, PATCH, HEAD, OPTIONS)
- Request/response interception system
- Configurable timeouts, SSL settings, and proxy configurations
- Advanced cookie management (memory and file-based storage)
- Automatic redirect handling
- Built-in retry mechanism
- Caching support
- Advanced logging system with multiple levels

## Platform Bindings

### Android (AAR)
- JNI wrapper provides Java/Kotlin API access to the C++ core
- See `jni_wrapper.cpp` for implementation
- Uses unified C interface for interoperability

### iOS (Framework)
- Objective-C++ wrapper provides Swift/Objective-C API access
- See `objc_wrapper.mm` for implementation
- Wraps C++ functionality with native-like interface

## Build Commands

### General Build
```bash
mkdir build && cd build
cmake ..
make
```

### Build with Specific Configuration
```bash
# Debug build
cmake -DCMAKE_BUILD_TYPE=Debug ..
make

# Release build
cmake -DCMAKE_BUILD_TYPE=Release ..
make
```

### Building Platform Bindings

#### Android AAR
```bash
# Requires Android NDK
./build_android.sh
```

#### iOS Framework
```bash
# Requires Xcode toolchain
./build_ios.sh
```

## Development Commands

### Build Single Component
```bash
cd build
make network_client  # Build only the core library
```

### Run Tests
```bash
# After building
make test
# Or run specific test binary
./tests/network_tests
```

### Code Formatting
```bash
# The project uses standard C++ formatting, ensure consistency
clang-format -i [file]
```

## File Structure

### Source Organization
- `src/config/`: Platform configuration and detection
- `src/core/`: Core client and call implementations
- `src/interceptors/`: Request/response interceptors (logging, retry)
- `src/models/`: Data models (headers, cookies, URL)
- `src/storage/`: Cookie and cache storage implementations
- `src/transport/`: Network transport adapters
- `src/utils/`: Utility classes (logging, file locking, platform adapters)

### Platform Binding Files
- `unified_network_interface.*`: C interface for cross-platform interoperability
- `jni_wrapper.*`: Android JNI implementation
- `objc_wrapper.*`: iOS Objective-C++ wrapper

## Common Patterns

### Error Handling
- Exceptions are thrown for network errors
- Return codes used in C interface
- Logger used for detailed diagnostics

### Thread Safety
- Atomic operations for concurrent access
- Mutex protection for shared resources
- Thread-safe logging system

### Extension Points
- Interceptor pattern for request/response processing
- Pluggable cookie stores and caches
- Configurable timeouts and SSL settings