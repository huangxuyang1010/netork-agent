# Network Client Library - Cross-Platform Distribution

## Project Structure
```
netork-agent/
├── network_client.h          # Main library header
├── network_client.cpp        # Main library implementation
├── src/
│   ├── config/
│   │   ├── network_config.h  # Cross-platform configuration
│   │   ├── timeouts.h
│   │   ├── proxy.h
│   │   └── ssl_config.h
│   ├── core/
│   │   ├── client.h
│   │   ├── call.h
│   │   └── chain.h
│   ├── interceptors/
│   │   ├── interceptor.h
│   │   ├── retry_interceptor.h
│   │   └── logging_interceptor.h
│   ├── models/
│   │   ├── headers.h
│   │   ├── url.h
│   │   ├── cookie.h
│   │   └── models.h
│   ├── storage/
│   │   ├── cache.h
│   │   ├── cookie_store.h
│   │   ├── memory_cookie_store.h
│   │   └── file_cookie_store.h
│   ├── transport/
│   │   ├── http_client.h
│   │   └── cpr_adapter.h
│   └── utils/
│       └── platform_file_locker.h
├── tests/                    # Unit tests
├── examples/                 # Usage examples
├── build-scripts/            # Cross-platform build scripts
├── CMakeLists.txt            # Primary build configuration
├── README.md                 # Main documentation
├── BUILD_INSTRUCTIONS.md     # Build instructions
├── cross_platform_analysis.md # Compatibility analysis
└── LICENSE
```

## Platform Support Matrix

| Platform | Status | Architecture | Notes |
|----------|--------|--------------|-------|
| macOS (Apple Silicon) | ✅ Full | ARM64 | Universal builds supported |
| macOS (Intel) | ✅ Full | x86_64 | Universal builds supported |
| iOS | ✅ Full | ARM64, x86_64 | Simulator and device builds |
| Windows (x64) | ✅ Full | x86_64 | MSVC and MinGW support |
| Windows (ARM64) | ✅ Full | ARM64 | Experimental support |
| Linux (x86_64) | ✅ Full | x86_64 | GCC and Clang tested |
| Linux (ARM64) | ✅ Full | ARM64 | Tested on Raspberry Pi |
| Android | ✅ Full | ARM64, ARMv7, x86_64, x86 | NDK r21+ required |
| HarmonyOS | ⚠️ WIP | ARM64, ARMv7 | Based on Android NDK compatibility |
| WebAssembly | ❌ Planned | WASM | Future support planned |

## Installation Methods

### CMake Integration (Recommended)
```cmake
# In your CMakeLists.txt
find_package(PkgConfig REQUIRED)

# Option 1: Add as subdirectory (if included in project)
add_subdirectory(path/to/netork-agent)

# Option 2: Find installed package
find_package(network_client REQUIRED)

target_link_libraries(your_target network_client::network_client)
```

### Manual Integration

#### For C++ Projects:
1. Copy header files to your include path
2. Build the library separately
3. Link with `-lnetwork_client -lcpr -lnlohmann_json -lpthread`
4. Include appropriate platform libraries (security frameworks, etc.)

#### For Android (CMake):
```cmake
# In your app's CMakeLists.txt
add_library(network_client STATIC IMPORTED)
set_target_properties(network_client PROPERTIES
    IMPORTED_LOCATION ${CMAKE_SOURCE_DIR}/libs/${ANDROID_ABI}/libnetwork_client.a)

target_link_libraries(your_app network_client)
```

#### For iOS (Xcode):
1. Add the source files to your project
2. Link with appropriate frameworks (Security, CFNetwork)
3. Add header search paths

## API Compatibility

### Versioning Policy
We follow Semantic Versioning 2.0:
- MAJOR version for incompatible API changes
- MINOR version for functionality added in backward-compatible manner
- PATCH version for backward-compatible bug fixes

### Backward Compatibility
- Public API is guaranteed to remain stable within the same major version
- New features are added as opt-in extensions
- Deprecated APIs remain functional for 2 minor versions before removal

## Platform-Specific Guidelines

### Android
- Target API Level: 21+
- Build Tools: NDK r21 or newer
- Permissions: Requires INTERNET permission
- Memory: Optimized for mobile constraints
- Battery: Efficient connection pooling

### iOS
- Minimum Deployment Target: iOS 11.0
- Framework Dependencies: Security, CFNetwork
- App Store Compliance: Fully compliant
- Memory: ARC-compatible
- Background Processing: Proper lifecycle management

### Windows
- Minimum Version: Windows 7 SP1
- Runtime: Requires MSVC redistributables
- Architecture: Both 32-bit and 64-bit supported
- Security: Certificate validation follows Windows policies

### Linux
- Distributions: Ubuntu 18.04+, CentOS 7+, Debian 10+
- Compiler: GCC 8+ or Clang 7+
- Libraries: libcurl3, libc++14+
- Security: Certificate validation via system CA bundle

## Performance Characteristics

### Concurrent Request Handling
- Default: Up to 64 concurrent requests globally
- Per-host: Up to 5 concurrent requests per host
- Adjustable: Both limits can be configured

### Memory Management
- Efficient: Minimal allocations for common operations
- RAII: Resource Acquisition Is Initialization pattern
- Leak-free: Automatic cleanup of connections and resources

### Network Efficiency
- Connection Pooling: Reuses TCP connections when possible
- HTTP/2 Support: Automatic upgrade when available
- Compression: Automatic request/response compression
- Proxy Support: HTTP, SOCKS proxies supported

## Security Considerations

### Transport Security
- TLS 1.2+: Enforced by default
- Certificate Validation: Enabled by default
- Pinning: Custom certificate pinning possible
- Cipher Suites: Strong cipher enforcement

### Data Protection
- Cookie Handling: Domain and path validation
- Referrer Policy: Configurable
- Authentication: Multiple schemes supported
- Data Sanitization: Automatic input validation

## Troubleshooting

### Common Issues

#### Linking Errors
- Ensure all dependencies are linked: `-lcpr -lnlohmann_json -lpthread`
- On macOS: Add security frameworks: `-framework Security -framework CoreFoundation`
- On Windows: Link appropriate runtime libraries

#### SSL/TLS Issues
- Update CA certificates
- Configure proxy settings if behind corporate firewall
- Verify system date/time is correct

#### File Locking Issues
- On NFS/remote filesystems, file locking may not work properly
- Consider using MemoryCookieStore instead of FileCookieStore in such cases

### Platform-Specific Troubleshooting

#### Android
- Check INTERNET permission in AndroidManifest.xml
- For network security config on Android 9+, add cleartext traffic permit if needed

#### iOS
- Ensure App Transport Security settings allow your endpoints
- For enterprise distribution, proper provisioning profiles are required

## Known Limitations

### Current Limitations
- No support for HTTP/3 (QUIC) - planned for future version
- Limited WebSockets support - requires separate library
- No automatic request deduplication - implement at application layer

### Platform-Specific Limitations
- Windows: FileCookieStore uses Windows-style file locking
- iOS: App Store review requires justification for network access
- Android: May require additional proguard rules for release builds

## Future Roadmap

### Planned Features
- HTTP/3 (QUIC) support
- WebSocket integration
- Server-Sent Events (SSE) support
- Enhanced connection pooling
- Pluggable DNS resolver

### Platform Expansions
- WebAssembly (Emscripten)
- HarmonyOS native support
- Embedded systems (IoT) targeting
- Real-time OS support

## Support

For issues and questions:
1. Check the FAQ and troubleshooting sections above
2. Report bugs on the GitHub repository
3. For commercial support, contact [support-email]
4. Community support available on [forum-link]