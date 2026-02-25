#ifndef NETWORK_CORE_CHAIN_H
#define NETWORK_CORE_CHAIN_H

#include <memory>
#include <vector>
#include <atomic>
#include <functional>

namespace network {

class Request;
class Response;
class Interceptor;
class NetworkClient;

using InterceptorPtr = std::shared_ptr<Interceptor>;

class Chain {
public:
    Chain(const Request& request, const std::vector<InterceptorPtr>& interceptors, 
          size_t index, NetworkClient* client);
    
    Request& request() { return request_; }
    const Request& request() const { return request_; }
    
    Response proceed(const Request& request);
    NetworkClient* client() { return client_; }
    
private:
    Request request_;
    std::vector<InterceptorPtr> interceptors_;
    size_t index_;
    NetworkClient* client_;
};

class Call {
public:
    Call(NetworkClient& client, const Request& request);
    
    const Request& request() const { return request_; }
    
    Response execute();
    void executeAsync(std::function<void(Response)> onResponse, 
                      std::function<void(const std::exception&)> onError = nullptr);
    
    void cancel();
    bool isCancelled() const { return cancelled_.load(); }
    bool isExecuted() const { return executed_.load(); }
    
private:
    NetworkClient& client_;
    Request request_;
    std::atomic<bool> cancelled_{false};
    std::atomic<bool> executed_{false};
};

}

#endif
