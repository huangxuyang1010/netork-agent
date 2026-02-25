#include <iostream>
#include <thread>
#include <chrono>
#include "network_client.h"

using namespace network;

int main() {
    std::cout << "=== Network Client Demo ===" << std::endl;
    
    NetworkClient client;
    
    client.timeouts(Timeouts().connectTimeout(std::chrono::seconds(10))
                              .readTimeout(std::chrono::seconds(30)));
    
    client.addInterceptor(std::make_shared<LoggingInterceptor>());
    
    std::cout << "\n--- Synchronous GET Request ---" << std::endl;
    try {
        Request request("https://httpbin.org/get");
        
        auto call = client.newCall(request);
        Response response = call.execute();
        
        std::cout << "Status: " << response.statusCode() << " " << response.statusMessage() << std::endl;
        std::cout << "URL: " << response.url() << std::endl;
        std::cout << "Time: " << response.elapsedMilliseconds() << "ms" << std::endl;
        
        std::string body = response.bodyString();
        if (body.length() > 200) {
            body = body.substr(0, 200) + "...";
        }
        std::cout << "Body: " << body << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
    }
    
    std::cout << "\n--- Synchronous POST Request ---" << std::endl;
    try {
        Request request("https://httpbin.org/post");
        request.method(HttpMethod::POST);
        request.headers().set("Content-Type", "application/json");
        request.body(R"({"name": "test", "value": 123})");
        
        auto call = client.newCall(request);
        Response response = call.execute();
        
        std::cout << "Status: " << response.statusCode() << std::endl;
        std::cout << "Time: " << response.elapsedMilliseconds() << "ms" << std::endl;
        
        std::string body = response.bodyString();
        if (body.length() > 200) {
            body = body.substr(0, 200) + "...";
        }
        std::cout << "Body: " << body << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
    }
    
    std::cout << "\n--- Asynchronous Request ---" << std::endl;
    try {
        Request request("https://httpbin.org/delay/2");
        
        auto call = client.newCall(request);
        
        std::cout << "Starting async request..." << std::endl;
        
        std::atomic<bool> completed{false};
        call.executeAsync(
            [&completed](Response response) {
                std::cout << "Async Response received!" << std::endl;
                std::cout << "Status: " << response.statusCode() << std::endl;
                std::cout << "Time: " << response.elapsedMilliseconds() << "ms" << std::endl;
                completed = true;
            },
            [](const std::exception& e) {
                std::cerr << "Async Error: " << e.what() << std::endl;
            }
        );
        
        while (!completed) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
    }
    
    std::cout << "\n--- Per-call Configuration ---" << std::endl;
    try {
        auto client2 = client.newBuilder();
        client2->timeouts(Timeouts().readTimeout(std::chrono::seconds(5)));
        
        Request request("https://httpbin.org/get");
        Response response = client2->newCall(request).execute();
        
        std::cout << "Status: " << response.statusCode() << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
    }
    
    std::cout << "\n--- File Cookie Store Test ---" << std::endl;
    try {
        auto cookieStore = std::make_shared<FileCookieStore>("/tmp/test_cookies.txt");
        
        Cookie sessionCookie;
        sessionCookie.name = "session_id";
        sessionCookie.value = "abc123xyz";
        sessionCookie.domain = ".httpbin.org";
        sessionCookie.path = "/";
        sessionCookie.expiresAt = std::chrono::system_clock::to_time_t(
            std::chrono::system_clock::now() + std::chrono::hours(24)
        );
        
        cookieStore->setCookie(sessionCookie);
        cookieStore->saveToFile();
        
        std::cout << "Saved cookie to file" << std::endl;
        
        auto client3 = std::make_unique<NetworkClient>();
        client3->cookieStore(cookieStore);
        client3->loadCookies();
        
        std::cout << "Loaded cookies: session_id = " << client3->getCookie("session_id") << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "Cookie Error: " << e.what() << std::endl;
    }
    
    std::cout << "\n--- Memory Cookie Store Test ---" << std::endl;
    try {
        auto memoryStore = std::make_shared<MemoryCookieStore>();
        
        Cookie testCookie;
        testCookie.name = "user_token";
        testCookie.value = "token456";
        testCookie.domain = "example.com";
        testCookie.path = "/";
        
        memoryStore->setCookie(testCookie);
        
        auto cookies = memoryStore->getCookies();
        std::cout << "Memory store has " << cookies.size() << " cookies" << std::endl;
        for (const auto& c : cookies) {
            std::cout << "  - " << c.name << " = " << c.value << std::endl;
        }
        
        memoryStore->clearCookies();
        cookies = memoryStore->getCookies();
        std::cout << "After clear: " << cookies.size() << " cookies" << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "Memory Cookie Error: " << e.what() << std::endl;
    }
    
    std::cout << "\n=== Demo Complete ===" << std::endl;
    
    return 0;
}
