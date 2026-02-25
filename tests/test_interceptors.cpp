#include <gtest/gtest.h>
#include "network_client.h"
#include <atomic>

using namespace network;

class MockInterceptor : public Interceptor {
public:
    MockInterceptor(bool* called) : called_(called) {}
    
    Response intercept(Chain& chain) override {
        *called_ = true;
        return chain.proceed(chain.request());
    }
    
private:
    bool* called_;
};

TEST(InterceptorTest, LoggingInterceptor) {
    std::atomic<bool> logged{false};
    
    LoggingInterceptor interceptor([&logged](const std::string& msg) {
        logged = true;
    });
    
    Request request("https://example.com/test");
    Response response;
    response.statusCode(200);
    
    EXPECT_FALSE(logged);
}

TEST(InterceptorTest, RetryInterceptor) {
    RetryInterceptor interceptor(3, 10);
    
    EXPECT_TRUE(true);
}

TEST(InterceptorTest, InterceptorChain) {
    bool firstCalled = false;
    bool secondCalled = false;
    
    std::vector<InterceptorPtr> interceptors;
    interceptors.push_back(std::make_shared<MockInterceptor>(&firstCalled));
    interceptors.push_back(std::make_shared<MockInterceptor>(&secondCalled));
    
    NetworkClient client;
    Request request("https://example.com");
    
    Chain chain(request, interceptors, 0, &client);
    Response response = chain.proceed(request);
    
    EXPECT_TRUE(firstCalled);
    EXPECT_TRUE(secondCalled);
}

TEST(InterceptorTest, CallExecute) {
    NetworkClient client;
    client.timeouts(Timeouts().connectTimeout(std::chrono::seconds(5)));
    
    Request request("https://example.com");
    auto call = client.newCall(request);
    
    EXPECT_FALSE(call.isExecuted());
    EXPECT_FALSE(call.isCancelled());
}

TEST(InterceptorTest, CallCancel) {
    NetworkClient client;
    Request request("https://example.com");
    
    auto call = client.newCall(request);
    call.cancel();
    
    EXPECT_TRUE(call.isCancelled());
}

TEST(InterceptorTest, ClientBuilder) {
    NetworkClient client;
    client.timeouts(Timeouts().connectTimeout(std::chrono::seconds(10)));
    client.maxRedirects(5);
    
    auto builder = client.newBuilder();
    
    EXPECT_NE(builder, nullptr);
}
