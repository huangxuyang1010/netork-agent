#ifndef NETWORK_CLIENT_H
#define NETWORK_CLIENT_H

#include "src/config/network_config.h"
#include "src/platform/platform_adapters.h"
#include "src/utils/platform_file_locker.h"
#include "src/utils/logger.h"
#include <string>
#include <map>
#include <memory>
#include <vector>
#include <functional>
#include <chrono>
#include <mutex>
#include <atomic>
#include <exception>
#include <iostream>
#include <optional>
#include <variant>
#include <thread>
#include <queue>

#include <nlohmann/json.hpp>

namespace network {

enum class HttpMethod {
    GET,
    POST,
    PUT,
    DELETE,
    PATCH,
    HEAD,
    OPTIONS
};

enum class HttpProtocol {
    HTTP,
    HTTPS
};

class Headers {
public:
    Headers() = default;
    
    std::string get(const std::string& name) const;
    std::vector<std::string> getAll(const std::string& name) const;
    void set(const std::string& name, const std::string& value);
    void add(const std::string& name, const std::string& value);
    void remove(const std::string& name);
    bool has(const std::string& name) const;
    
    std::map<std::string, std::string>::const_iterator begin() const { return headers_.begin(); }
    std::map<std::string, std::string>::const_iterator end() const { return headers_.end(); }
    
private:
    std::map<std::string, std::string> headers_;
};

class Url {
public:
    Url() = default;
    explicit Url(const std::string& url);

    std::string scheme() const { return scheme_; }
    std::string host() const { return host_; }
    int port() const { return port_; }
    std::string path() const { return path_; }
    std::string query() const { return query_; }
    std::string toString() const;

    void scheme(const std::string& s) { scheme_ = s; }
    void host(const std::string& h) { host_ = h; }
    void port(int p) { port_ = p; }
    void path(const std::string& p) { path_ = p; }
    void query(const std::string& q) { query_ = q; }

private:
    static int getDefaultPortForScheme(const std::string& scheme);

    std::string scheme_;
    std::string host_;
    int port_ = 80;
    std::string path_;
    std::string query_;
};

using Body = std::variant<std::monostate, std::string, std::vector<uint8_t>>;

class Request {
public:
    Request() = default;
    explicit Request(const std::string& url);
    Request(const Url& url, HttpMethod method);
    
    Url& url() { return url_; }
    const Url& url() const { return url_; }
    
    HttpMethod method() const { return method_; }
    void method(HttpMethod m) { method_ = m; }
    
    Headers& headers() { return headers_; }
    const Headers& headers() const { return headers_; }
    
    Body& body() { return body_; }
    const Body& body() const { return body_; }
    bool hasBody() const;
    
    void body(std::string b) { body_ = std::move(b); }
    void body(std::vector<uint8_t> b) { body_ = std::move(b); }
    
private:
    Url url_;
    HttpMethod method_ = HttpMethod::GET;
    Headers headers_;
    Body body_;
};

class Response {
public:
    Response() = default;
    
    int statusCode() const { return statusCode_; }
    void statusCode(int code) { statusCode_ = code; }
    
    std::string statusMessage() const { return statusMessage_; }
    void statusMessage(const std::string& msg) { statusMessage_ = msg; }
    
    const Headers& headers() const { return headers_; }
    Headers& headers() { return headers_; }
    
    const Body& body() const { return body_; }
    Body& body() { return body_; }
    void body(const Body& b) { body_ = b; }
    void body(Body&& b) { body_ = std::move(b); }
    
    std::string bodyString() const;
    std::vector<uint8_t> bodyBytes() const;
    
    std::string url() const { return url_; }
    void url(const std::string& u) { url_ = u; }
    
    long elapsedMilliseconds() const { return elapsedMs_; }
    void elapsedMilliseconds(long ms) { elapsedMs_ = ms; }
    
    bool isRedirect() const;
    bool isSuccessful() const;
    
private:
    int statusCode_ = 0;
    std::string statusMessage_;
    Headers headers_;
    Body body_;
    std::string url_;
    long elapsedMs_ = 0;
};

class Cache {
public:
    virtual ~Cache() = default;
    virtual std::optional<Response> get(const Request& request) = 0;
    virtual void put(const Request& request, const Response& response) = 0;
    virtual void invalidate(const Request& request) = 0;
    virtual void clear() = 0;
};

using CachePtr = std::shared_ptr<Cache>;

struct Cookie {
    std::string name;
    std::string value;
    std::string domain;
    std::string path;
    int64_t expiresAt = 0;
    bool secure = false;
    bool httpOnly = false;
    bool hostOnly = false;
    
    std::string toNetscapeFormat() const;
    static Cookie fromNetscapeLine(const std::string& line);
    bool isExpired() const;
    bool matches(const std::string& domain, const std::string& path, bool isSecure) const;
};

class CookieStore {
public:
    virtual ~CookieStore() = default;
    virtual std::vector<Cookie> getCookies() = 0;
    virtual void setCookie(const Cookie& cookie) = 0;
    virtual void setCookies(const std::vector<Cookie>& cookies) = 0;
    virtual void clearCookies() = 0;
    virtual void clearExpiredCookies() = 0;
};

using CookieStorePtr = std::shared_ptr<CookieStore>;

class MemoryCookieStore : public CookieStore {
public:
    MemoryCookieStore() = default;
    
    std::vector<Cookie> getCookies() override;
    void setCookie(const Cookie& cookie) override;
    void setCookies(const std::vector<Cookie>& cookies) override;
    void clearCookies() override;
    void clearExpiredCookies() override;
    
private:
    std::vector<Cookie> cookies_;
    std::mutex mutex_;
};

class FileCookieStore : public CookieStore {
public:
    explicit FileCookieStore(const std::string& filePath);
    ~FileCookieStore() override;

    std::vector<Cookie> getCookies() override;
    void setCookie(const Cookie& cookie) override;
    void setCookies(const std::vector<Cookie>& cookies) override;
    void clearCookies() override;
    void clearExpiredCookies() override;

    void loadFromFile();
    void saveToFile();

private:
    std::string filePath_;
    std::vector<Cookie> cookies_;
    std::mutex mutex_;
    bool needsFlush_ = false;

    bool acquireLock(bool write);
    void releaseLock();
    int lockHandle_;
};

class Chain;

class Interceptor {
public:
    virtual ~Interceptor() = default;
    virtual Response intercept(Chain& chain) = 0;
};

using InterceptorPtr = std::shared_ptr<Interceptor>;

class Chain {
public:
    Chain(const Request& request, const std::vector<InterceptorPtr>& interceptors, 
          size_t index, class NetworkClient* client);
    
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

class RetryInterceptor : public Interceptor {
public:
    RetryInterceptor(int maxRetries = 3, int retryDelayMs = 1000, int maxTotalTimeMs = 60000);

    Response intercept(Chain& chain) override;

private:
    int maxRetries_;
    int retryDelayMs_;
    int maxTotalTimeMs_;
    std::chrono::steady_clock::time_point startTime_;
};

class LoggingInterceptor : public Interceptor {
public:
    using Logger = std::function<void(const std::string&)>;

    explicit LoggingInterceptor(std::shared_ptr<network::Logger> logger = nullptr);
    Response intercept(Chain& chain) override;

    void setLogger(std::shared_ptr<network::Logger> logger) { logger_ = logger; }

private:
    std::shared_ptr<network::Logger> logger_;
};

class Timeouts {
public:
    Timeouts() = default;
    
    std::chrono::milliseconds connectTimeout() const { return connectTimeout_; }
    std::chrono::milliseconds readTimeout() const { return readTimeout_; }
    std::chrono::milliseconds writeTimeout() const { return writeTimeout_; }
    std::chrono::milliseconds callTimeout() const { return callTimeout_; }
    
    Timeouts& connectTimeout(std::chrono::milliseconds t) { connectTimeout_ = t; return *this; }
    Timeouts& readTimeout(std::chrono::milliseconds t) { readTimeout_ = t; return *this; }
    Timeouts& writeTimeout(std::chrono::milliseconds t) { writeTimeout_ = t; return *this; }
    Timeouts& callTimeout(std::chrono::milliseconds t) { callTimeout_ = t; return *this; }
    
private:
    std::chrono::milliseconds connectTimeout_{30000};
    std::chrono::milliseconds readTimeout_{30000};
    std::chrono::milliseconds writeTimeout_{30000};
    std::chrono::milliseconds callTimeout_{0};
};

class Proxy {
public:
    Proxy() = default;
    Proxy(const std::string& host, int port);
    Proxy(const std::string& type, const std::string& host, int port);
    
    std::string type() const { return type_; }
    std::string host() const { return host_; }
    int port() const { return port_; }
    
    void setAuth(const std::string& username, const std::string& password);
    std::string auth() const { return auth_; }
    
    bool isValid() const { return !host_.empty(); }
    
private:
    std::string type_ = "HTTP";
    std::string host_;
    int port_ = 0;
    std::string auth_;
};

class SslConfig {
public:
    SslConfig() = default;
    
    void verifyPeer(bool verify) { verifyPeer_ = verify; }
    bool verifyPeer() const { return verifyPeer_; }
    
    void verifyHost(bool verify) { verifyHost_ = verify; }
    bool verifyHost() const { return verifyHost_; }
    
    void caInfo(const std::string& path) { caInfo_ = path; }
    std::string caInfo() const { return caInfo_; }
    
    void clientCert(const std::string& cert, const std::string& key);
    
private:
    bool verifyPeer_ = true;
    bool verifyHost_ = true;
    std::string caInfo_;
    std::string clientCert_;
    std::string clientKey_;
};

class Authenticator {
public:
    virtual ~Authenticator() = default;
    virtual std::optional<std::pair<std::string, std::string>> authenticate(
        const Response& response, const Request& request) = 0;
};

using AuthenticatorPtr = std::shared_ptr<Authenticator>;

class Call {
public:
    Call(class NetworkClient& client, const Request& request);
    
    const Request& request() const { return request_; }
    
    Response execute();
    void executeAsync(std::function<void(Response)> onResponse, 
                      std::function<void(const std::exception&)> onError = nullptr);
    
    void cancel();
    bool isCancelled() const { return cancelled_.load(); }
    bool isExecuted() const { return executed_.load(); }
    
private:
    class NetworkClient& client_;
    Request request_;
    std::atomic<bool> cancelled_{false};
    std::atomic<bool> executed_{false};
};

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

    // 辅助函数，用于安全重定向验证
    bool isValidRedirectLocation(const std::string& originalHost, const std::string& redirectLocation);
    static bool isIpAddress(const std::string& host);
    static bool isPrivateAddress(const std::string& ip);

    // Logging functionality
    NetworkClient& setLogger(std::shared_ptr<network::Logger> logger) { logger_ = logger; return *this; }
    std::shared_ptr<network::Logger> getLogger() const { return logger_; }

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

    std::shared_ptr<network::Logger> logger_;
};

class JsonResponseParser {
public:
    template<typename T>
    static T parseJson(const Response& response) {
        T result;
        auto jsonStr = response.bodyString();
        nlohmann::json j = nlohmann::json::parse(jsonStr);
        result = j.get<T>();
        return result;
    }
};

class FormBody {
public:
    FormBody& add(const std::string& key, const std::string& value) {
        data_[key] = value;
        return *this;
    }
    
    std::string encode() const;
    
private:
    std::map<std::string, std::string> data_;
};

class MultipartBody {
public:
    MultipartBody();
    MultipartBody& addPart(const std::string& name, const std::string& content,
                          const std::string& contentType = "text/plain");
    MultipartBody& addFile(const std::string& name, const std::string& filename,
                          const std::vector<uint8_t>& content,
                          const std::string& contentType = "application/octet-stream");
    
    std::string boundary() const { return boundary_; }
    std::string encode() const;
    
private:
    std::string boundary_;
    std::vector<std::pair<std::string, std::variant<std::string, std::pair<std::string, std::vector<uint8_t>>>>> parts_;
};

std::string methodToString(HttpMethod method);

class NetworkException : public std::exception {
public:
    NetworkException(int code, const std::string& message)
        : code_(code), message_(message) {}
    
    int code() const { return code_; }
    const char* what() const noexcept override { return message_.c_str(); }
    
private:
    int code_;
    std::string message_;
};

}

#endif
