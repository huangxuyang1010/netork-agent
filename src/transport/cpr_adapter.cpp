#include "transport/cpr_adapter.h"

#include "models/models.h"
#include "models/headers.h"
#include "models/url.h"
#include "config/timeouts.h"
#include "config/proxy.h"
#include "config/ssl_config.h"
#include "storage/cookie_store.h"

#include <cpr/cpr.h>
#include <chrono>
#include <string>
#include <vector>

namespace network {

class CprAdapter::Impl {
public:
    Timeouts timeouts_;
    Proxy proxy_;
    SslConfig sslConfig_;
    CookieStore* cookieStore_ = nullptr;
};

CprAdapter::CprAdapter() : impl_(std::make_unique<Impl>()) {}

CprAdapter::~CprAdapter() = default;

Response CprAdapter::send(const Request& request) {
    auto startTime = std::chrono::steady_clock::now();
    
    std::string urlStr = request.url().toString();
    cpr::Url url{urlStr};
    cpr::Header cprHeaders;
    for (const auto& [key, value] : request.headers()) {
        cprHeaders[key] = value;
    }
    
    std::string bodyContent;
    const Body& reqBody = request.body();
    if (std::holds_alternative<std::string>(reqBody)) {
        bodyContent = std::get<std::string>(reqBody);
    } else if (std::holds_alternative<std::vector<uint8_t>>(reqBody)) {
        const auto& bytes = std::get<std::vector<uint8_t>>(reqBody);
        bodyContent = std::string(bytes.begin(), bytes.end());
    }
    
    int timeoutMs = static_cast<int>(std::chrono::duration_cast<std::chrono::milliseconds>(impl_->timeouts_.callTimeout()).count());
    
    cpr::Response cprResponse;
    
    if (request.method() == HttpMethod::GET) {
        cprResponse = cpr::Get(url, cprHeaders, cpr::Timeout(timeoutMs));
    } else if (request.method() == HttpMethod::POST) {
        if (!bodyContent.empty()) {
            cprResponse = cpr::Post(url, cprHeaders, cpr::Body(bodyContent), cpr::Timeout(timeoutMs));
        } else {
            cprResponse = cpr::Post(url, cprHeaders, cpr::Timeout(timeoutMs));
        }
    } else if (request.method() == HttpMethod::PUT) {
        if (!bodyContent.empty()) {
            cprResponse = cpr::Put(url, cprHeaders, cpr::Body(bodyContent), cpr::Timeout(timeoutMs));
        } else {
            cprResponse = cpr::Put(url, cprHeaders, cpr::Timeout(timeoutMs));
        }
    } else if (request.method() == HttpMethod::DELETE) {
        cprResponse = cpr::Delete(url, cprHeaders, cpr::Timeout(timeoutMs));
    } else if (request.method() == HttpMethod::PATCH) {
        if (!bodyContent.empty()) {
            cprResponse = cpr::Patch(url, cprHeaders, cpr::Body(bodyContent), cpr::Timeout(timeoutMs));
        } else {
            cprResponse = cpr::Patch(url, cprHeaders, cpr::Timeout(timeoutMs));
        }
    } else if (request.method() == HttpMethod::HEAD) {
        cprResponse = cpr::Head(url, cprHeaders, cpr::Timeout(timeoutMs));
    } else if (request.method() == HttpMethod::OPTIONS) {
        cprResponse = cpr::Options(url, cprHeaders, cpr::Timeout(timeoutMs));
    }
    
    auto endTime = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime).count();
    
    Response response;
    response.statusCode(static_cast<int>(cprResponse.status_code));
    response.statusMessage(cprResponse.reason);
    response.url(static_cast<std::string>(cprResponse.url));
    response.elapsedMilliseconds(static_cast<long>(duration));
    
    for (const auto& [key, value] : cprResponse.header) {
        response.headers().set(key, value);
    }
    
    std::string text = cprResponse.text;
    if (!text.empty()) {
        response.body(text);
    }
    
    return response;
}

void CprAdapter::configureTimeouts(const Timeouts& timeouts) {
    impl_->timeouts_ = timeouts;
}

void CprAdapter::configureProxy(const Proxy& proxy) {
    impl_->proxy_ = proxy;
}

void CprAdapter::configureSsl(const SslConfig& sslConfig) {
    impl_->sslConfig_ = sslConfig;
}

void CprAdapter::configureCookies(CookieStore* cookieStore) {
    impl_->cookieStore_ = cookieStore;
}

}
