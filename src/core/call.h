#ifndef NETWORK_CORE_CALL_H
#define NETWORK_CORE_CALL_H

#include <memory>
#include <vector>
#include <atomic>
#include <functional>

namespace network {

class Request;
class Response;
class NetworkClient;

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
