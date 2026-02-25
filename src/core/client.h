#ifndef NETWORK_CORE_CLIENT_H
#define NETWORK_CORE_CLIENT_H

#include <memory>
#include <map>
#include <atomic>
#include <optional>
#include <functional>

namespace network {

class Request;
class Response;
class Call;
class Interceptor;
class Cache;
class Authenticator;
class Timeouts;
class Proxy;
class SslConfig;
class CookieStore;

using InterceptorPtr = std::shared_ptr<Interceptor>;
using CachePtr = std::shared_ptr<Cache>;
using AuthenticatorPtr = std::shared_ptr<Authenticator>;
using CookieStorePtr = std::shared_ptr<CookieStore>;

class NetworkClient {
public:
    friend class Chain;
    
    explicit NetworkClient();
    ~NetworkClient();
    
    NetworkClient(const NetworkClient&) = delete;
    NetworkClient& operator=(const NetworkClient&) = delete;
    
    static NetworkClient& getDefault();
    
    Call newCall(const Request& request);
    
    NetworkClient& addInterceptor(InterceptorPtr interceptor);
    NetworkClient& addNetworkInterceptor(InterceptorPtr interceptor);
    
    NetworkClient& cache(CachePtr cache);
    CachePtr cache() const { return cache_; }
    
    NetworkClient& authenticator(AuthenticatorPtr auth) { authenticator_ = auth; return *this; }
    AuthenticatorPtr authenticator() const { return authenticator_; }
    
    NetworkClient& timeouts(const Timeouts& timeouts) { timeouts_ = timeouts; return *this; }
    const Timeouts& timeouts() const { return timeouts_; }
    
    NetworkClient& proxy(const Proxy& proxy) { proxy_ = proxy; return *this; }
    const Proxy& proxy() const { return proxy_; }
    
    NetworkClient& sslConfig(const SslConfig& ssl) { sslConfig_ = ssl; return *this; }
    const SslConfig& sslConfig() const { return sslConfig_; }
    
    NetworkClient& followRedirects(bool follow) { followRedirects_ = follow; return *this; }
    bool followRedirects() const { return followRedirects_; }
    
    NetworkClient& maxRedirects(int max) { maxRedirects_ = max; return *this; }
    int maxRedirects() const { return maxRedirects_; }
    
    NetworkClient& maxConcurrentRequests(int max) { maxConcurrent_ = max; return *this; }
    int maxConcurrentRequests() const { return maxConcurrent_; }
    
    NetworkClient& maxHostConcurrentRequests(int max) { maxHostConcurrent_ = max; return *this; }
    int maxHostConcurrentRequests() const { return maxHostConcurrent_; }
    
    std::unique_ptr<NetworkClient> newBuilder();
    
    NetworkClient& addCookie(const std::string& name, const std::string& value);
    std::string getCookie(const std::string& name) const;
    void clearCookies();
    
    NetworkClient& cookieStore(CookieStorePtr store);
    CookieStorePtr cookieStore() const { return cookieStore_; }
    NetworkClient& loadCookies();
    NetworkClient& saveCookies();
    
    Response sendRequest(const Request& request);
    Response processResponse(const Response& response, const Request& originalRequest);
    
private:
    std::vector<InterceptorPtr> interceptors_;
    std::vector<InterceptorPtr> networkInterceptors_;
    CachePtr cache_;
    AuthenticatorPtr authenticator_;
    Timeouts timeouts_;
    Proxy proxy_;
    SslConfig sslConfig_;
    bool followRedirects_ = true;
    int maxRedirects_ = 20;
    int maxConcurrent_ = 64;
    int maxHostConcurrent_ = 5;
    
    std::map<std::string, std::string> cookies_;
    CookieStorePtr cookieStore_;
    
    std::atomic<int> currentRequests_{0};
    std::map<std::string, std::atomic<int>> hostRequests_;
    
    std::atomic<bool> cancelled_{false};
};

class Authenticator {
public:
    virtual ~Authenticator() = default;
    virtual std::optional<std::pair<std::string, std::string>> authenticate(
        const Response& response, const Request& request) = 0;
};

}

#endif
