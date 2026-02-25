# Network Client Library

A cross-platform C++ HTTP client library designed to provide robust networking capabilities across multiple platforms including Windows, macOS, Linux, Android, iOS, and HarmonyOS.

## Features

- Modern C++17 API design inspired by popular libraries like OkHttp
- Support for HTTP/HTTPS protocols
- Multiple HTTP methods (GET, POST, PUT, DELETE, PATCH, HEAD, OPTIONS)
- Request/response interception support
- Configurable timeouts, SSL settings, and proxy configurations
- Advanced cookie management with both memory and file-based storage
- Automatic redirect handling
- Built-in retry mechanism
- Request/response caching support
- Thread-safe design for concurrent requests
- **Advanced logging system** with multiple log levels and platform-specific sinks
- **Unified interface bindings** for Android (AAR) and iOS (Framework)

## Architecture

The library uses a layered architecture:

```
┌─────────────────┐
│    Application  │
├─────────────────┤
│   NetworkClient │
├─────────────────┤
│   Interceptors  │
├─────────────────┤
│   Transports    │
│    (CPR/Curl)   │
└─────────────────┘
```

## Unified Interface Bindings

The library provides standardized bindings for mobile platforms:

### Android (AAR)
- Java/Kotlin API with familiar Retrofit-like interface
- JNI wrapper for native C++ performance
- Full support for coroutines and async/await
- Built with Android Studio/Gradle compatibility

### iOS (Framework)
- Swift/Objective-C API with native feel
- Objective-C++ wrapper for C++ core
- CocoaPods support for easy integration
- Framework distribution for minimal integration effort

## Logging System

The library now includes an advanced logging system with:
- Multiple log levels (DEBUG, INFO, WARN, ERROR, FATAL)
- Platform-specific log sinks (Android's logcat, standard console, etc.)
- Thread-safe logging
- Centralized logger management
- Configurable log format with timestamps and thread IDs

### Using the Logging System

```cpp
#include "network_client.h"

using namespace network;

int main() {
    // Get a logger instance
    auto logger = Logger::getInstance("MyApp.Network");

    // Set log level (default is INFO)
    logger->setLogLevel(LogLevel::DEBUG);

    // Use logging macros
    NETWORK_LOG_DEBUG(logger, "Debug message");
    NETWORK_LOG_INFO(logger, "Info message");
    NETWORK_LOG_WARN(logger, "Warning message");
    NETWORK_LOG_ERROR(logger, "Error message");
    NETWORK_LOG_FATAL(logger, "Fatal message");

    // Assign logger to NetworkClient
    NetworkClient client;
    client.setLogger(logger);

    return 0;
}
```

## Cross-Platform Compatibility

This library is designed to work across multiple platforms:

- **Windows**: Full compatibility using Windows file locking API
- **macOS**: Compatible with Apple's Unix-like environment
- **Linux**: Native support for Linux systems
- **Android**: Compatible with Android NDK builds
- **iOS**: Designed to comply with Apple's guidelines
- **HarmonyOS**: Compatible with HarmonyOS application development

### Platform-Specific Notes

#### File Locking
The library uses a platform abstraction layer for file locking operations:
- **Unix/Linux/macOS**: Uses `flock()` system call
- **Windows**: Uses `LockFileEx()` API
- **Android/iOS/HarmonyOS**: Uses appropriate platform-specific locking

## Build System Improvements

- Improved CMake configuration with better dependency management
- Enhanced error handling and logging throughout the codebase
- More robust exception handling in critical paths
- Added comprehensive cookie loading/saving logging

## Usage Examples

### Basic Request

```cpp
#include "network_client.h"

using namespace network;

int main() {
    // Create logger instance
    auto logger = Logger::getInstance("NetworkExample");
    logger->setLogLevel(LogLevel::DEBUG);

    NetworkClient client;
    client.setLogger(logger);

    Request request("https://api.example.com/users");
    request.method(HttpMethod::GET);
    request.headers().set("Accept", "application/json");

    Call call = client.newCall(request);
    Response response = call.execute();

    if (response.isSuccessful()) {
        std::cout << "Response: " << response.bodyString() << std::endl;
    } else {
        std::cout << "Request failed: " << response.statusCode() << std::endl;
    }

    return 0;
}
```

### Using the Unified Interface Bindings

#### Android (Java/Kotlin)
```kotlin
// In your Android app
val client = NetworkClient()
val response = client.performGet(
    "https://api.example.com/data",
    mapOf("User-Agent" to "MyApp/1.0")
)

// Or with async
client.performGetAsync("https://api.example.com/data",
    headers = mapOf("User-Agent" to "MyApp/1.0"),
    callback = object : HttpResponseDelegate {
        override fun onSuccess(data: ByteArray, headers: Map<String, String>, statusCode: Int) {
            // Handle success
        }

        override fun onFailure(error: Exception) {
            // Handle error
        }
    })
```

#### iOS (Swift)
```swift
// In your iOS app
let client = NetworkClient()
let response = try client.performGet(
    "https://api.example.com/data",
    headers: ["User-Agent": "MyApp/1.0"]
)

// Or with async
client.performGet("https://api.example.com/data",
    headers: ["User-Agent": "MyApp/1.0"]) { data, headers, statusCode in
    // Handle response
} onError: { error in
    // Handle error
}
```

### Request with Custom Interceptors

```cpp
#include "network_client.h"

using namespace network;

int main() {
    NetworkClient client;

    // Add logging interceptor with custom logger
    auto logger = Logger::getInstance("MyInterceptor");
    auto loggingInterceptor = std::make_shared<LoggingInterceptor>(logger);
    client.addInterceptor(loggingInterceptor);

    Request request("https://api.example.com/data");
    request.method(HttpMethod::GET);

    Response response = client.newCall(request).execute();

    return 0;
}
```

### Advanced Configuration

```cpp
#include "network_client.h"

using namespace network;

int main() {
    NetworkClient client;

    // Configure timeouts
    client.timeouts(Timeouts{}
        .connectTimeout(std::chrono::seconds(30))
        .readTimeout(std::chrono::seconds(60)));

    // Configure proxy
    client.proxy(Proxy{"proxy.example.com", 8080});

    // Configure SSL
    SslConfig sslConfig;
    sslConfig.verifyPeer(true);
    sslConfig.verifyHost(true);
    client.sslConfig(sslConfig);

    // Set up cookie storage
    client.cookieStore(std::make_shared<FileCookieStore>("cookies.txt"));

    // Set logger
    client.setLogger(Logger::getInstance("AdvancedExample"));

    return 0;
}
```

## Testing

Unit tests are located in the `tests/` directory and use the Google Test framework. To run tests:

```bash
cd build
make test
# or
./tests/network_tests
```

## Integration

### For Android Applications

Include the AAR in your Android project. The library provides a familiar Java/Kotlin API with Retrofit-like patterns:

1. Add the AAR as a dependency
2. Use the NetworkClient API in your Java/Kotlin code
3. Leverage the async/await support for coroutine integration

### For iOS Applications

Include the Framework in your iOS project. The library provides native-feeling Swift/Objective-C APIs:

1. Add the Framework to your Xcode project
2. Import NetworkClient in your Swift/Objective-C files
3. Use the API as you would any native networking library

### For Windows Applications

Link against the static library and ensure dependencies (libcurl) are available at runtime.

## API Reference

### Core Classes

- `NetworkClient`: Main entry point for network operations
- `Request`: Represents an HTTP request with URL, headers, body, etc.
- `Response`: Represents an HTTP response with status, headers, body, etc.
- `Call`: Handles individual request execution
- `Interceptor`: Interface for request/response interception
- `CookieStore`: Interface for cookie persistence
- `Cache`: Interface for response caching
- `Logger`: Advanced logging system with multiple log levels

## Security Considerations

- All SSL certificates are verified by default
- Secure cookie handling with domain and path checking
- Protection against common security vulnerabilities
- Input sanitization for URLs and headers

## Performance Optimization

- Connection pooling for efficient resource reuse
- Asynchronous request support
- Configurable thread pool for concurrent requests
- Efficient memory management with RAII

## Contributing

Contributions are welcome! Please follow these guidelines:

1. Fork the repository
2. Create a feature branch
3. Add tests for new functionality
4. Submit a pull request

## License

This project is licensed under the MIT License - see the LICENSE file for details.