/**
 * @file cross_platform_demo.cpp
 * @brief Cross-platform demonstration of Network Client Library
 *
 * This demo shows how to use the Network Client Library across different platforms
 * with appropriate configurations for each platform.
 */

#include "network_client.h"
#include <iostream>
#include <memory>

using namespace network;

// Platform-specific initialization
#ifdef NETWORK_PLATFORM_WINDOWS
    #include <windows.h>
    void platform_init() {
        // Windows-specific initialization
        SetConsoleOutputCP(CP_UTF8);
    }
#elif defined(NETWORK_PLATFORM_ANDROID)
    #include <android/log.h>
    #define TAG "NetworkDemo"
    void platform_init() {
        // Android-specific initialization
        __android_log_print(ANDROID_LOG_INFO, TAG, "Network demo started");
    }
#elif defined(NETWORK_PLATFORM_IOS) || defined(NETWORK_PLATFORM_MACOS)
    #include <CoreFoundation/CoreFoundation.h>
    void platform_init() {
        // iOS/macOS-specific initialization
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.1, false);
    }
#else
    void platform_init() {
        // Generic initialization for other platforms
    }
#endif

int main() {
    std::cout << "Cross-Platform Network Client Demo" << std::endl;
    std::cout << "Platform: " << NETWORK_PLATFORM_NAME << std::endl;
    std::cout << "Architecture: " << NETWORK_ARCH_STRING << std::endl;

    platform_init();

    try {
        // Create network client
        NetworkClient client;

        // Add platform-aware logging
        client.addInterceptor(std::make_shared<LoggingInterceptor>(
            [](const std::string& msg) {
#ifdef NETWORK_PLATFORM_ANDROID
                __android_log_print(ANDROID_LOG_DEBUG, TAG, "%s", msg.c_str());
                std::cout << "[ANDROID] " << msg << std::endl;
#else
                std::cout << "[LOG] " << msg << std::endl;
#endif
            }));

        // Configure platform-appropriate settings
#ifdef NETWORK_PLATFORM_ANDROID
        // Android-specific configurations
        client.timeouts(Timeouts{}
            .connectTimeout(std::chrono::seconds(15))
            .readTimeout(std::chrono::seconds(30)));
#elif defined(NETWORK_PLATFORM_IOS)
        // iOS-specific configurations
        client.timeouts(Timeouts{}
            .connectTimeout(std::chrono::seconds(10))
            .readTimeout(std::chrono::seconds(20)));
        // On iOS, may need specific SSL configurations for App Store compliance
        SslConfig sslConfig;
        sslConfig.verifyPeer(true);
        sslConfig.verifyHost(true);
        client.sslConfig(sslConfig);
#elif defined(NETWORK_PLATFORM_WINDOWS)
        // Windows-specific configurations
        client.timeouts(Timeouts{}
            .connectTimeout(std::chrono::seconds(10))
            .readTimeout(std::chrono::seconds(30)));
#else
        // Default configurations
        client.timeouts(Timeouts{}
            .connectTimeout(std::chrono::seconds(10))
            .readTimeout(std::chrono::seconds(20)));
#endif

        // Create a sample request
        Request request("https://httpbin.org/user-agent");
        request.method(HttpMethod::GET);

        // Set platform-specific user agent
        std::string userAgent = "NetworkClient-Demo/1.0 ";
        userAgent += "(" + std::string(NETWORK_PLATFORM_NAME) + "; " +
                     std::string(NETWORK_ARCH_STRING) + ")";
        request.headers().set("User-Agent", userAgent);

        std::cout << "Making request with User-Agent: " << userAgent << std::endl;

        // Execute request
        Call call = client.newCall(request);
        Response response = call.execute();

        std::cout << "Response Status: " << response.statusCode() << std::endl;
        std::cout << "Response Successful: " << (response.isSuccessful() ? "Yes" : "No") << std::endl;

        if (response.isSuccessful()) {
            std::cout << "Response Body Preview: " <<
                         response.bodyString().substr(0, 200) << "..." << std::endl;
        }

        // Demonstrate cookie handling with platform-aware storage
#ifdef NETWORK_PLATFORM_ANDROID
        // On Android, store cookies in app's private storage
        client.cookieStore(std::make_shared<FileCookieStore>("/data/data/your.package.name/cookies.txt"));
#elif defined(NETWORK_PLATFORM_IOS)
        // On iOS, use appropriate app container path
        client.cookieStore(std::make_shared<FileCookieStore>("Library/Cookies.txt"));
#elif defined(NETWORK_PLATFORM_WINDOWS)
        // On Windows, use AppData
        client.cookieStore(std::make_shared<FileCookieStore>("%APPDATA%/cookies.txt"));
#else
        // On Unix-like systems, use home directory
        const char* homeDir = std::getenv("HOME");
        std::string cookiePath = homeDir ? std::string(homeDir) + "/.network_cookies.txt" : "./cookies.txt";
        client.cookieStore(std::make_shared<FileCookieStore>(cookiePath));
#endif

        // Save cookies
        client.saveCookies();
        std::cout << "Cookies saved successfully" << std::endl;

        // Demonstrate advanced features
        std::cout << "\nDemonstrating advanced features:" << std::endl;

        // Add retry interceptor
        client.addInterceptor(std::make_shared<RetryInterceptor>(3, 1000));

        // Create another request to demonstrate redirect handling
        Request redirectRequest("https://httpbin.org/redirect/1");  // This redirects once
        redirectRequest.method(HttpMethod::GET);

        Call redirectCall = client.newCall(redirectRequest);
        Response redirectResponse = redirectCall.execute();

        std::cout << "Redirect request status: " << redirectResponse.statusCode() << std::endl;
        std::cout << "Followed redirects successfully" << std::endl;

    } catch (const NetworkException& e) {
        std::cerr << "Network Exception (" << e.code() << "): " << e.what() << std::endl;
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "General Exception: " << e.what() << std::endl;
        return 1;
    }

    std::cout << "\nCross-platform demo completed successfully!" << std::endl;

#ifdef NETWORK_PLATFORM_ANDROID
    __android_log_print(ANDROID_LOG_INFO, TAG, "Demo completed successfully");
#endif

    return 0;
}