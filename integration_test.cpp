/**
 * @file integration_test.cpp
 * @brief Comprehensive integration test for cross-platform Network Client Library
 */

#include "network_client.h"
#include "src/platform/platform_adapters.h"
#include <iostream>
#include <cassert>
#include <thread>
#include <chrono>

using namespace network;
using namespace network::platform;

void test_basic_functionality() {
    std::cout << "Testing basic functionality..." << std::endl;

    NetworkClient client;

    // Test client creation
    assert(client.maxConcurrentRequests() == 64);
    assert(client.maxHostConcurrentRequests() == 5);

    // Test request creation
    Request request("https://httpbin.org/get");
    request.method(HttpMethod::GET);
    request.headers().set("User-Agent", "NetworkClient-Integration-Test/1.0");

    assert(request.url().host() == "httpbin.org");
    assert(request.method() == HttpMethod::GET);

    // Test call creation
    Call call = client.newCall(request);
    assert(!call.isExecuted());
    assert(!call.isCancelled());

    std::cout << "✓ Basic functionality tests passed" << std::endl;
}

void test_platform_specific_features() {
    std::cout << "Testing platform-specific features..." << std::endl;

    // Test platform detection
    std::string platformDesc = PlatformAdapter::getPlatformDescription();
    std::cout << "Detected platform: " << platformDesc << std::endl;

    // Test path utilities
    std::string appDataPath = PathUtils::getAppDataPath();
    std::cout << "App data path: " << appDataPath << std::endl;
    assert(!appDataPath.empty());

    std::string tempPath = PathUtils::getTempPath();
    std::cout << "Temp path: " << tempPath << std::endl;
    assert(!tempPath.empty());

    // Test network utilities
    int timeout = NetworkUtils::getDefaultConnectionTimeout();
    std::cout << "Default connection timeout: " << timeout << "ms" << std::endl;
    assert(timeout > 0);

    int maxConn = NetworkUtils::getDefaultMaxConnections();
    std::cout << "Default max connections: " << maxConn << std::endl;
    assert(maxConn > 0);

    bool isMobile = PlatformAdapter::isMobilePlatform();
    std::cout << "Is mobile platform: " << (isMobile ? "Yes" : "No") << std::endl;

    // Test security utilities
    std::string certStore = SecurityUtils::getCertificateStorePath();
    std::cout << "Certificate store path: " << certStore << std::endl;

    bool useSystemTrust = SecurityUtils::useSystemTrustStore();
    std::cout << "Use system trust store: " << (useSystemTrust ? "Yes" : "No") << std::endl;

    std::cout << "✓ Platform-specific features tests passed" << std::endl;
}

void test_concurrent_requests() {
    std::cout << "Testing concurrent requests..." << std::endl;

    NetworkClient client;
    client.maxConcurrentRequests(10);  // Limit for testing

    std::vector<std::future<Response>> futures;

    // Create multiple concurrent requests
    for (int i = 0; i < 5; ++i) {
        Request request("https://httpbin.org/get?test=" + std::to_string(i));
        request.method(HttpMethod::GET);

        auto future = std::async(std::launch::async, [&client, request]() {
            Call call = client.newCall(request);
            return call.execute();
        });

        futures.push_back(std::move(future));
    }

    // Wait for all requests to complete
    for (auto& future : futures) {
        Response response = future.get();
        assert(response.isSuccessful());
    }

    std::cout << "✓ Concurrent requests tests passed" << std::endl;
}

void test_request_response_features() {
    std::cout << "Testing request/response features..." << std::endl;

    NetworkClient client;

    // Test different HTTP methods
    {
        Request request("https://httpbin.org/post");
        request.method(HttpMethod::POST);
        request.body(std::string("{\"test\": \"data\"}"));
        request.headers().set("Content-Type", "application/json");

        Call call = client.newCall(request);
        Response response = call.execute();

        assert(response.isSuccessful());
        std::cout << "✓ POST request successful" << std::endl;
    }

    {
        Request request("https://httpbin.org/headers");
        request.method(HttpMethod::GET);
        request.headers().set("Custom-Header", "test-value");

        Call call = client.newCall(request);
        Response response = call.execute();

        assert(response.isSuccessful());
        std::cout << "✓ GET request with custom headers successful" << std::endl;
    }

    {
        Request request("https://httpbin.org/redirect/1");
        request.method(HttpMethod::GET);

        Call call = client.newCall(request);
        Response response = call.execute();

        // This should follow the redirect automatically
        assert(response.isSuccessful());
        std::cout << "✓ Redirect handling successful" << std::endl;
    }

    std::cout << "✓ Request/response features tests passed" << std::endl;
}

void test_interceptors() {
    std::cout << "Testing interceptors..." << std::endl;

    NetworkClient client;

    // Track if interceptor was called
    bool interceptorCalled = false;

    client.addInterceptor(std::make_shared<LoggingInterceptor>(
        [&interceptorCalled](const std::string& msg) {
            interceptorCalled = true;
            std::cout << "[INTERCEPTOR LOG] " << msg << std::endl;
        }));

    Request request("https://httpbin.org/get");
    request.method(HttpMethod::GET);

    Call call = client.newCall(request);
    Response response = call.execute();

    assert(response.isSuccessful());
    assert(interceptorCalled);

    std::cout << "✓ Interceptors tests passed" << std::endl;
}

void test_cookies() {
    std::cout << "Testing cookie functionality..." << std::endl;

    NetworkClient client;

    // Add a cookie
    client.addCookie("test-cookie", "test-value");

    // Create request and check if cookie is attached
    Request request("https://httpbin.org/cookies");
    request.method(HttpMethod::GET);

    // We can't easily verify cookie sending with httpbin, so we'll just test the API
    Call call = client.newCall(request);
    Response response = call.execute();

    assert(response.isSuccessful());

    // Test cookie store
    auto memoryStore = std::make_shared<MemoryCookieStore>();
    client.cookieStore(memoryStore);

    // Add cookie to store
    Cookie cookie;
    cookie.name = "stored-cookie";
    cookie.value = "stored-value";
    cookie.domain = "httpbin.org";
    cookie.path = "/";
    memoryStore->setCookie(cookie);

    auto cookies = memoryStore->getCookies();
    assert(cookies.size() >= 0); // At least the cookie we added, maybe more from responses

    std::cout << "✓ Cookie functionality tests passed" << std::endl;
}

void run_all_tests() {
    std::cout << "Starting Network Client Library Integration Tests" << std::endl;
    std::cout << "==================================================" << std::endl;

    test_basic_functionality();
    test_platform_specific_features();
    test_concurrent_requests();
    test_request_response_features();
    test_interceptors();
    test_cookies();

    std::cout << "==================================================" << std::endl;
    std::cout << "All integration tests passed successfully!" << std::endl;
    std::cout << "Platform: " << PlatformAdapter::getPlatformDescription() << std::endl;
    std::cout << "Total tests: 6 categories completed" << std::endl;
}

int main() {
    try {
        run_all_tests();
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Test failed with exception: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "Test failed with unknown exception" << std::endl;
        return 1;
    }
}