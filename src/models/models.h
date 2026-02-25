#ifndef NETWORK_MODELS_H
#define NETWORK_MODELS_H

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

#include "headers.h"
#include "url.h"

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
