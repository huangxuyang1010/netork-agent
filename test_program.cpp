#include "network_client.h"
#include <iostream>

using namespace network;

int main() {
    std::cout << "Testing Network Client Library..." << std::endl;

    // 创建客户端实例
    NetworkClient client;

    // 添加日志拦截器
    client.addInterceptor(std::make_shared<LoggingInterceptor>(
        [](const std::string& msg) {
            std::cout << "[LOG] " << msg << std::endl;
        }));

    // 创建请求对象
    Request request("https://httpbin.org/get");
    request.method(HttpMethod::GET);
    request.headers().set("User-Agent", "NetworkClient/1.0");

    try {
        // 执行请求
        Call call = client.newCall(request);
        Response response = call.execute();

        std::cout << "Status Code: " << response.statusCode() << std::endl;
        std::cout << "Successful: " << (response.isSuccessful() ? "Yes" : "No") << std::endl;

        if (response.isSuccessful()) {
            std::cout << "Response Body Length: " << response.bodyString().length() << " characters" << std::endl;
            std::cout << "First 200 chars of response: " <<
                         response.bodyString().substr(0, 200) << "..." << std::endl;
        }
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
    }

    std::cout << "Test completed successfully!" << std::endl;
    return 0;
}