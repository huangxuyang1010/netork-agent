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

## Building

### Prerequisites

- C++17 compatible compiler
- CMake 3.20 or higher
- Git (for dependency fetching)

### Build Instructions

```bash
mkdir build
cd build
cmake ..
make
```

### Dependencies

The library automatically fetches its dependencies using CMake's FetchContent module:

- **libcpr**: C++ Requests library (based on libcurl)
- **nlohmann/json**: JSON manipulation library

## Usage Examples

### Basic Request

```cpp
#include "network_client.h"

using namespace network;

int main() {
    NetworkClient client;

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

### Request with Custom Interceptors

```cpp
#include "network_client.h"

using namespace network;

class LoggingInterceptor : public Interceptor {
public:
    Response intercept(Chain& chain) override {
        auto& request = chain.request();
        std::cout << "Sending request to: " << request.url().toString() << std::endl;

        Response response = chain.proceed(request);
        std::cout << "Received response: " << response.statusCode() << std::endl;

        return response;
    }
};

int main() {
    NetworkClient client;
    client.addInterceptor(std::make_shared<LoggingInterceptor>());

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

Add the library to your Android project by building it as a static library and linking it with your application.

### For iOS Applications

Include the library in your Xcode project, ensuring all dependencies are properly linked.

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