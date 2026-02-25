# Platform Bindings for Network Client Library

This document describes how to create platform-specific bindings for the Network Client Library, enabling native language access on Android and iOS.

## Overview

The network client library provides a unified C++ core with platform-specific bindings:
- Android: AAR package with Java/Kotlin API
- iOS: Framework with Swift/Objective-C API

## Architecture

The binding architecture consists of:

1. **Core C++ Library** (`network_client.*`) - The main implementation
2. **Unified C Interface** (`unified_network_interface.*`) - C-compatible API for interop
3. **Platform Bindings** - Language-specific wrappers
   - Android: JNI wrapper (`jni_wrapper.*`)
   - iOS: Objective-C++ wrapper (`objc_wrapper.*`)

## Android Binding (AAR)

### Components
- Java API classes
- JNI C++ implementation
- Compiled native libraries for multiple ABIs

### Build Process
1. Generate JNI headers from Java source
2. Compile C++ code with Android NDK
3. Package as AAR with compiled native libraries

### Example Usage (Kotlin)
```kotlin
val client = NetworkClient()
val response = client.performGet(
    "https://api.example.com/data",
    mapOf("User-Agent" to "MyApp/1.0")
)
```

## iOS Binding (Framework)

### Components
- Objective-C++ wrapper around C++ core
- Objective-C/Swift interfaces
- Compiled static library

### Build Process
1. Compile C++ code with iOS toolchain
2. Create Objective-C wrapper classes
3. Package as iOS Framework

### Example Usage (Swift)
```swift
let client = NetworkClient()
let response = client.performGet(
    "https://api.example.com/data",
    headers: ["User-Agent": "MyApp/1.0"]
)
```

## Unified Interface Design Principles

### Common Features
- Identical method signatures across platforms
- Consistent error handling
- Similar configuration options
- Equivalent feature sets

### Type Mapping
- C++ `std::string` ↔ Java `String` / Objective-C `NSString`
- C++ `std::vector<uint8_t>` ↔ Java `byte[]` / Objective-C `NSData`
- C++ `std::map<std::string, std::string>` ↔ Java `Map<String, String>` / Objective-C `NSDictionary`

## Building the Bindings

See `BINDINGS_BUILD_INSTRUCTIONS.md` for detailed build instructions for each platform.