#include "network_client.h"
#include "src/utils/logger.h"
#include <cpr/cpr.h>
#include <sstream>
#include <chrono>
#include <thread>
#include <regex>
#include <algorithm>
#include <fstream>
#include <ctime>
#include <cstring>
#include "src/utils/platform_file_locker.h"

namespace network {

static bool startsWith(const std::string& str, const std::string& prefix) {
    return str.size() >= prefix.size() &&
           str.compare(0, prefix.size(), prefix) == 0;
}

std::string Cookie::toNetscapeFormat() const {
    std::ostringstream oss;
    bool domainFlag = startsWith(domain, ".") ? true : false;
    int64_t expire = expiresAt > 0 ? expiresAt : 0;
    oss << domain << "\t"
        << (startsWith(domain, ".") ? "TRUE" : "FALSE") << "\t"
        << path << "\t"
        << (secure ? "TRUE" : "FALSE") << "\t"
        << expire << "\t"
        << name << "\t"
        << value;
    return oss.str();
}

Cookie Cookie::fromNetscapeLine(const std::string& line) {
    Cookie cookie;
    std::istringstream iss(line);
    std::string field;

    std::vector<std::string> fields;
    while (std::getline(iss, field, '\t')) {
        fields.push_back(field);
    }

    // 验证字段数量 - Netscape cookie格式要求至少有7个字段
    if (fields.size() >= 7) {
        try {
            cookie.domain = fields[0];
            // 字段1是flag，字段2是路径
            cookie.path = fields[2];
            cookie.secure = (fields[3] == "TRUE");

            // 安全地转换过期时间，防止溢出
            try {
                cookie.expiresAt = std::stoll(fields[4]);
            } catch (const std::invalid_argument&) {
                cookie.expiresAt = 0; // 无效时间则设为永不过期
            } catch (const std::out_of_range&) {
                cookie.expiresAt = 0; // 溢出则设为永不过期
            }

            cookie.name = fields[5];
            cookie.value = fields[6];
            cookie.hostOnly = !startsWith(cookie.domain, ".");
        } catch (const std::exception&) {
            // 如果任何字段解析失败，则返回空cookie
            NETWORK_LOG_WARN(Logger::getInstance("Cookie"),
                "Invalid Netscape cookie format: field access failed");
        }
    } else {
        NETWORK_LOG_WARN(Logger::getInstance("Cookie"),
            "Invalid Netscape cookie format: expected 7+ fields, got " + std::to_string(fields.size()));
    }

    return cookie;
}

bool Cookie::isExpired() const {
    if (expiresAt == 0) return false;
    return std::chrono::system_clock::to_time_t(std::chrono::system_clock::now()) > expiresAt;
}

bool Cookie::matches(const std::string& domain, const std::string& path, bool isSecure) const {
    if (secure && !isSecure) return false;

    if (hostOnly) {
        if (domain != this->domain) return false;
    } else {
        if (domain.find(this->domain) == std::string::npos) return false;
    }

    if (path.find(this->path) != 0) return false;

    return true;
}

std::vector<Cookie> MemoryCookieStore::getCookies() {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<Cookie> result;
    for (const auto& cookie : cookies_) {
        if (!cookie.isExpired()) {
            result.push_back(cookie);
        }
    }
    return result;
}

void MemoryCookieStore::setCookie(const Cookie& cookie) {
    std::lock_guard<std::mutex> lock(mutex_);
    cookies_.push_back(cookie);
}

void MemoryCookieStore::setCookies(const std::vector<Cookie>& newCookies) {
    std::lock_guard<std::mutex> lock(mutex_);
    cookies_ = newCookies;
}

void MemoryCookieStore::clearCookies() {
    std::lock_guard<std::mutex> lock(mutex_);
    cookies_.clear();
}

void MemoryCookieStore::clearExpiredCookies() {
    std::lock_guard<std::mutex> lock(mutex_);
    cookies_.erase(
        std::remove_if(cookies_.begin(), cookies_.end(),
            [](const Cookie& c) { return c.isExpired(); }),
        cookies_.end()
    );
}

FileCookieStore::FileCookieStore(const std::string& filePath)
    : filePath_(filePath), needsFlush_(false), lockHandle_(-1) {
    loadFromFile();
}

FileCookieStore::~FileCookieStore() {
    if (needsFlush_) {
        saveToFile();
    }
    if (lockHandle_ >= 0) {
        releaseLock();
    }
}

std::vector<Cookie> FileCookieStore::getCookies() {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<Cookie> result;
    for (const auto& cookie : cookies_) {
        if (!cookie.isExpired()) {
            result.push_back(cookie);
        }
    }
    return result;
}

void FileCookieStore::setCookie(const Cookie& cookie) {
    std::lock_guard<std::mutex> lock(mutex_);
    cookies_.push_back(cookie);
    needsFlush_ = true;
}

void FileCookieStore::setCookies(const std::vector<Cookie>& newCookies) {
    std::lock_guard<std::mutex> lock(mutex_);
    cookies_ = newCookies;
    needsFlush_ = true;
}

void FileCookieStore::clearCookies() {
    std::lock_guard<std::mutex> lock(mutex_);
    cookies_.clear();
    needsFlush_ = true;
}

void FileCookieStore::clearExpiredCookies() {
    std::lock_guard<std::mutex> lock(mutex_);
    auto before = cookies_.size();
    cookies_.erase(
        std::remove_if(cookies_.begin(), cookies_.end(),
            [](const Cookie& c) { return c.isExpired(); }),
        cookies_.end()
    );
    if (cookies_.size() != before) {
        needsFlush_ = true;
    }
}

void FileCookieStore::loadFromFile() {
    std::lock_guard<std::mutex> lock(mutex_);

    std::ifstream file(filePath_);
    if (!file.is_open()) {
        NETWORK_LOG_WARN(Logger::getInstance("FileCookieStore"),
            "Could not open cookie file for reading: " + filePath_);
        return;
    }

    std::string line;
    int lineCount = 0;
    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') {
            continue;
        }
        Cookie cookie = Cookie::fromNetscapeLine(line);
        if (!cookie.name.empty()) {
            cookies_.push_back(cookie);
            lineCount++;
        }
    }
    NETWORK_LOG_DEBUG(Logger::getInstance("FileCookieStore"),
        "Loaded " + std::to_string(lineCount) + " cookies from file: " + filePath_);
}

void FileCookieStore::saveToFile() {
    std::lock_guard<std::mutex> lock(mutex_);

    // 获取写锁
    if (!acquireLock(true)) {
        NETWORK_LOG_ERROR(Logger::getInstance("FileCookieStore"),
            "Could not acquire file lock for writing: " + filePath_);
        return;
    }

    try {
        std::ofstream file(filePath_, std::ios::out | std::ios::trunc);
        if (!file.is_open()) {
            NETWORK_LOG_ERROR(Logger::getInstance("FileCookieStore"),
                "Could not open cookie file for writing: " + filePath_);
            releaseLock();
            return;
        }

        file << "# Netscape HTTP Cookie File\n";
        file << "# This file was generated by network_client library\n";
        file << "# Generated at: " << std::time(nullptr) << "\n\n";

        int savedCookies = 0;
        for (const auto& cookie : cookies_) {
            if (!cookie.isExpired()) {
                file << cookie.toNetscapeFormat() << "\n";
                savedCookies++;
            }
        }

        NETWORK_LOG_DEBUG(Logger::getInstance("FileCookieStore"),
            "Saved " + std::to_string(savedCookies) + " cookies to file: " + filePath_);

        file.close();
    } catch (...) {
        NETWORK_LOG_ERROR(Logger::getInstance("FileCookieStore"),
            "Exception occurred while saving cookies to file: " + filePath_);
    }

    // 释放锁
    releaseLock();
    needsFlush_ = false;
}

bool FileCookieStore::acquireLock(bool write) {
    lockHandle_ = PlatformFileLocker::acquireLock(filePath_, write);
    return lockHandle_ >= 0;
}

void FileCookieStore::releaseLock() {
    if (lockHandle_ >= 0) {
        PlatformFileLocker::releaseLock(lockHandle_);
        lockHandle_ = -1;
    }
}

std::string methodToString(HttpMethod method) {
    switch (method) {
        case HttpMethod::GET: return "GET";
        case HttpMethod::POST: return "POST";
        case HttpMethod::PUT: return "PUT";
        case HttpMethod::DELETE: return "DELETE";
        case HttpMethod::PATCH: return "PATCH";
        case HttpMethod::HEAD: return "HEAD";
        case HttpMethod::OPTIONS: return "OPTIONS";
    }
    return "GET";
}

HttpMethod stringToMethod(const std::string& method) {
    if (method == "GET") return HttpMethod::GET;
    if (method == "POST") return HttpMethod::POST;
    if (method == "PUT") return HttpMethod::PUT;
    if (method == "DELETE") return HttpMethod::DELETE;
    if (method == "PATCH") return HttpMethod::PATCH;
    if (method == "HEAD") return HttpMethod::HEAD;
    if (method == "OPTIONS") return HttpMethod::OPTIONS;
    return HttpMethod::GET;
}

std::string Headers::get(const std::string& name) const {
    auto it = headers_.find(name);
    if (it != headers_.end()) {
        return it->second;
    }
    return "";
}

std::vector<std::string> Headers::getAll(const std::string& name) const {
    std::vector<std::string> results;
    for (const auto& [key, value] : headers_) {
        if (key == name) {
            results.push_back(value);
        }
    }
    return results;
}

void Headers::set(const std::string& name, const std::string& value) {
    headers_[name] = value;
}

void Headers::add(const std::string& name, const std::string& value) {
    headers_.insert({name, value});
}

void Headers::remove(const std::string& name) {
    headers_.erase(name);
}

bool Headers::has(const std::string& name) const {
    return headers_.find(name) != headers_.end();
}

Url::Url(const std::string& url) {
    size_t pos = url.find("://");
    if (pos != std::string::npos) {
        scheme_ = url.substr(0, pos);
        size_t restStart = pos + 3;

        size_t pathPos = url.find('/', restStart);
        std::string hostPart;
        if (pathPos != std::string::npos) {
            hostPart = url.substr(restStart, pathPos - restStart);
            path_ = url.substr(pathPos);
        } else {
            hostPart = url.substr(restStart);
            path_ = "/";
        }

        size_t portPos = hostPart.find(':');
        if (portPos != std::string::npos) {
            host_ = hostPart.substr(0, portPos);
            try {
                port_ = std::stoi(hostPart.substr(portPos + 1));
            } catch (const std::exception&) {
                // 如果端口无法解析，则使用默认端口
                port_ = getDefaultPortForScheme(scheme_);
            }
        } else {
            host_ = hostPart;
            port_ = Url::getDefaultPortForScheme(scheme_);
        }

        size_t queryPos = path_.find('?');
        if (queryPos != std::string::npos) {
            query_ = path_.substr(queryPos + 1);
            path_ = path_.substr(0, queryPos);
        }
    }
}

int Url::getDefaultPortForScheme(const std::string& scheme) {
    if (scheme == "https") return 443;
    if (scheme == "http") return 80;
    if (scheme == "ftp") return 21;
    if (scheme == "ssh") return 22;
    if (scheme == "telnet") return 23;
    if (scheme == "smtp") return 25;
    if (scheme == "pop3") return 110;
    if (scheme == "imap") return 143;
    // 对于未知协议，返回80作为默认值
    return 80;
}

std::string Url::toString() const {
    std::ostringstream oss;
    oss << scheme_ << "://" << host_;
    if ((scheme_ == "http" && port_ != 80) || (scheme_ == "https" && port_ != 443)) {
        oss << ":" << port_;
    }
    oss << path_;
    if (!query_.empty()) {
        oss << "?" << query_;
    }
    return oss.str();
}

Request::Request(const std::string& url) : url_(url) {}

Request::Request(const Url& url, HttpMethod method) : url_(url), method_(method) {}

bool Request::hasBody() const {
    return !std::holds_alternative<std::monostate>(body_);
}

std::string Response::bodyString() const {
    if (std::holds_alternative<std::string>(body_)) {
        return std::get<std::string>(body_);
    } else if (std::holds_alternative<std::vector<uint8_t>>(body_)) {
        const auto& bytes = std::get<std::vector<uint8_t>>(body_);
        return std::string(bytes.begin(), bytes.end());
    }
    return "";
}

std::vector<uint8_t> Response::bodyBytes() const {
    if (std::holds_alternative<std::vector<uint8_t>>(body_)) {
        return std::get<std::vector<uint8_t>>(body_);
    } else if (std::holds_alternative<std::string>(body_)) {
        const auto& str = std::get<std::string>(body_);
        return std::vector<uint8_t>(str.begin(), str.end());
    }
    return {};
}

bool Response::isRedirect() const {
    return statusCode_ >= 300 && statusCode_ < 400;
}

bool Response::isSuccessful() const {
    return statusCode_ >= 200 && statusCode_ < 300;
}

Chain::Chain(const Request& request, const std::vector<InterceptorPtr>& interceptors,
             size_t index, NetworkClient* client)
    : request_(request), interceptors_(interceptors), index_(index), client_(client) {}

Response Chain::proceed(const Request& request) {
    if (index_ >= interceptors_.size()) {
        return client_->sendRequest(request);
    }
    Chain nextChain(request, interceptors_, index_ + 1, client_);
    return interceptors_[index_]->intercept(nextChain);
}

RetryInterceptor::RetryInterceptor(int maxRetries, int retryDelayMs, int maxTotalTimeMs)
    : maxRetries_(maxRetries), retryDelayMs_(retryDelayMs), maxTotalTimeMs_(maxTotalTimeMs) {}

Response RetryInterceptor::intercept(Chain& chain) {
    int attempts = 0;
    startTime_ = std::chrono::steady_clock::now();

    while (true) {
        try {
            Response response = chain.proceed(chain.request());

            // 检查是否超过最大总时间
            auto currentTime = std::chrono::steady_clock::now();
            auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(currentTime - startTime_);
            if (elapsed.count() >= maxTotalTimeMs_) {
                NETWORK_LOG_WARN(chain.client()->getLogger(),
                    "Retry interceptor exceeded maximum total time (" + std::to_string(maxTotalTimeMs_) + "ms)");
                return response;
            }

            if (response.statusCode() >= 500 && attempts < maxRetries_) {
                attempts++;

                // 实现指数退避（增加随机抖动）
                int baseDelay = retryDelayMs_ * (1 << (attempts - 1));  // 指数增长
                int jitter = rand() % retryDelayMs_;  // 添加抖动避免雷同
                int totalDelay = std::min(baseDelay + jitter, 30000);  // 最大30秒

                NETWORK_LOG_DEBUG(chain.client()->getLogger(),
                    "Attempt " + std::to_string(attempts) + " failed with status " +
                    std::to_string(response.statusCode()) + ", retrying in " + std::to_string(totalDelay) + "ms");

                std::this_thread::sleep_for(std::chrono::milliseconds(totalDelay));
                continue;
            }
            return response;
        } catch (const std::exception& e) {
            // 检查是否超过最大总时间
            auto currentTime = std::chrono::steady_clock::now();
            auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(currentTime - startTime_);
            if (elapsed.count() >= maxTotalTimeMs_) {
                NETWORK_LOG_WARN(chain.client()->getLogger(),
                    "Retry interceptor exceeded maximum total time (" + std::to_string(maxTotalTimeMs_) + "ms)");
                throw;
            }

            if (attempts < maxRetries_) {
                attempts++;

                // 实现指数退避（增加随机抖动）
                int baseDelay = retryDelayMs_ * (1 << (attempts - 1));  // 指数增长
                int jitter = rand() % retryDelayMs_;  // 添加抖动避免雷同
                int totalDelay = std::min(baseDelay + jitter, 30000);  // 最大30秒

                NETWORK_LOG_DEBUG(chain.client()->getLogger(),
                    "Attempt " + std::to_string(attempts) + " failed with exception: " +
                    std::string(e.what()) + ", retrying in " + std::to_string(totalDelay) + "ms");

                std::this_thread::sleep_for(std::chrono::milliseconds(totalDelay));
            } else {
                NETWORK_LOG_ERROR(chain.client()->getLogger(),
                    "Retry interceptor exhausted all retries. Last error: " + std::string(e.what()));
                throw;
            }
        }
    }
}

LoggingInterceptor::LoggingInterceptor(std::shared_ptr<network::Logger> logger) : logger_(logger) {
    if (!logger_) {
        logger_ = network::Logger::getInstance("NetworkClient.LoggingInterceptor");
    }
}

Response LoggingInterceptor::intercept(Chain& chain) {
    auto& request = chain.request();
    NETWORK_LOG_DEBUG(logger_, "Sending request: " + request.url().toString() + " [" + methodToString(request.method()) + "]");

    auto startTime = std::chrono::steady_clock::now();
    Response response = chain.proceed(request);
    auto endTime = std::chrono::steady_clock::now();

    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime).count();
    NETWORK_LOG_DEBUG(logger_, "Received response: " + std::to_string(response.statusCode()) +
                                " in " + std::to_string(duration) + "ms");

    return response;
}

Proxy::Proxy(const std::string& host, int port) : host_(host), port_(port) {}

Proxy::Proxy(const std::string& type, const std::string& host, int port)
    : type_(type), host_(host), port_(port) {}

void Proxy::setAuth(const std::string& username, const std::string& password) {
    auth_ = username + ":" + password;
}

void SslConfig::clientCert(const std::string& cert, const std::string& key) {
    clientCert_ = cert;
    clientKey_ = key;
}

Call::Call(NetworkClient& client, const Request& request)
    : client_(client), request_(request) {}

Response Call::execute() {
    executed_ = true;
    if (cancelled_) {
        NETWORK_LOG_WARN(client_.getLogger(), "Call was cancelled before execution");
        throw NetworkException(0, "Call was cancelled");
    }
    return client_.sendRequest(request_);
}

void Call::executeAsync(std::function<void(Response)> onResponse,
                        std::function<void(const std::exception&)> onError) {
    executed_ = true;
    std::thread([this, onResponse, onError]() {
        try {
            if (cancelled_) {
                NETWORK_LOG_WARN(client_.getLogger(), "Async call was cancelled before execution");
                throw NetworkException(0, "Call was cancelled");
            }
            Response response = client_.sendRequest(request_);
            if (onResponse) {
                onResponse(response);
            }
        } catch (const std::exception& e) {
            NETWORK_LOG_ERROR(client_.getLogger(), "Async call failed: " + std::string(e.what()));
            if (onError) {
                onError(e);
            }
        }
    }).detach();
}

void Call::cancel() {
    cancelled_ = true;
    NETWORK_LOG_DEBUG(client_.getLogger(), "Call cancelled");
}

NetworkClient::~NetworkClient() = default;

NetworkClient::NetworkClient() = default;

NetworkClient& NetworkClient::getDefault() {
    static NetworkClient instance;
    return instance;
}

Call NetworkClient::newCall(const Request& request) {
    return Call(*this, request);
}

NetworkClient& NetworkClient::addInterceptor(InterceptorPtr interceptor) {
    interceptors_.push_back(interceptor);
    return *this;
}

NetworkClient& NetworkClient::addNetworkInterceptor(InterceptorPtr interceptor) {
    networkInterceptors_.push_back(interceptor);
    return *this;
}

NetworkClient& NetworkClient::cache(CachePtr cache) {
    cache_ = cache;
    return *this;
}

std::unique_ptr<NetworkClient> NetworkClient::newBuilder() {
    auto client = std::make_unique<NetworkClient>();
    client->interceptors_ = interceptors_;
    client->networkInterceptors_ = networkInterceptors_;
    client->cache_ = cache_;
    client->authenticator_ = authenticator_;
    client->timeouts_ = timeouts_;
    client->proxy_ = proxy_;
    client->sslConfig_ = sslConfig_;
    client->followRedirects_ = followRedirects_;
    client->maxRedirects_ = maxRedirects_;
    client->maxConcurrent_ = maxConcurrent_;
    client->maxHostConcurrent_ = maxHostConcurrent_;
    client->cookies_ = cookies_;
    client->logger_ = logger_;
    return client;
}

NetworkClient& NetworkClient::addCookie(const std::string& name, const std::string& value) {
    cookies_[name] = value;
    return *this;
}

std::string NetworkClient::getCookie(const std::string& name) const {
    auto it = cookies_.find(name);
    if (it != cookies_.end()) {
        return it->second;
    }
    return "";
}

void NetworkClient::clearCookies() {
    cookies_.clear();
    if (cookieStore_) {
        cookieStore_->clearCookies();
    }
}

NetworkClient& NetworkClient::cookieStore(CookieStorePtr store) {
    cookieStore_ = store;
    return *this;
}

NetworkClient& NetworkClient::loadCookies() {
    if (cookieStore_) {
        auto cookies = cookieStore_->getCookies();
        for (const auto& cookie : cookies) {
            cookies_[cookie.name] = cookie.value;
        }
    }
    return *this;
}

NetworkClient& NetworkClient::saveCookies() {
    if (cookieStore_) {
        std::vector<Cookie> cookies;
        for (const auto& [name, value] : cookies_) {
            Cookie cookie;
            cookie.name = name;
            cookie.value = value;
            cookies.push_back(cookie);
        }
        cookieStore_->setCookies(cookies);
    }
    return *this;
}

Response NetworkClient::sendRequest(const Request& request) {
    NETWORK_LOG_DEBUG(logger_, "Starting request: " + request.url().toString() + " [" + methodToString(request.method()) + "]");

    auto startTime = std::chrono::steady_clock::now();

    std::string urlStr = request.url().toString();
    std::string methodStr = methodToString(request.method());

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

    int timeoutMs = static_cast<int>(std::chrono::duration_cast<std::chrono::milliseconds>(timeouts_.callTimeout()).count());

    cpr::Response cprResponse;

    try {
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
    } catch (const std::exception& e) {
        NETWORK_LOG_ERROR(logger_, "Request failed with exception: " + std::string(e.what()));
        throw;
    }

    auto endTime = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime).count();

    NETWORK_LOG_DEBUG(logger_, "Request completed in " + std::to_string(duration) + "ms with status: " +
                                 std::to_string(cprResponse.status_code));

    Response response;
    response.statusCode(static_cast<int>(cprResponse.status_code));
    response.statusMessage(cprResponse.reason);
    response.url(static_cast<std::string>(cprResponse.url));

    for (const auto& [key, value] : cprResponse.header) {
        response.headers().set(key, value);
    }

    std::string text = cprResponse.text;
    if (!text.empty()) {
        response.body(text);
    }

    if (cache_) {
        cache_->put(request, response);
    }

    return processResponse(response, request);
}

Response NetworkClient::processResponse(const Response& response, const Request& originalRequest) {
    NETWORK_LOG_DEBUG(logger_, "Processing response with status: " + std::to_string(response.statusCode()));

    Response result = response;

    try {
        if (response.statusCode() == 401 && authenticator_) {
            auto credentials = authenticator_->authenticate(response, originalRequest);
            if (credentials) {
                Request newRequest = originalRequest;
                newRequest.headers().set("Authorization", "Basic " +
                    credentials->first + ":" + credentials->second);
                NETWORK_LOG_DEBUG(logger_, "Attempting authentication retry");
                return sendRequest(newRequest);
            }
        }

        if (followRedirects_ && response.isRedirect()) {
            static std::vector<int> redirectCodes = {301, 302, 303, 307, 308};
            if (std::find(redirectCodes.begin(), redirectCodes.end(), response.statusCode())
                != redirectCodes.end()) {
                std::string location = response.headers().get("Location");
                if (!location.empty()) {
                    // 验证重定向位置的安全性
                    if (!isValidRedirectLocation(originalRequest.url().host(), location)) {
                        NETWORK_LOG_WARN(logger_, "Rejecting unsafe redirect to: " + location);
                        return result; // 不跟随不安全的重定向
                    }

                    Request redirectRequest(location);
                    redirectRequest.method(originalRequest.method());
                    NETWORK_LOG_DEBUG(logger_, "Following redirect to: " + location);
                    return sendRequest(redirectRequest);
                } else {
                    NETWORK_LOG_WARN(logger_, "Redirect response missing Location header");
                }
            }
        }
    } catch (const std::exception& e) {
        NETWORK_LOG_ERROR(logger_, "Error processing response: " + std::string(e.what()));
        throw;
    }

    return result;
}

bool NetworkClient::isValidRedirectLocation(const std::string& originalHost, const std::string& redirectLocation) {
    // 检查重定向是否指向危险的协议
    if (redirectLocation.find("javascript:") == 0 ||
        redirectLocation.find("data:") == 0 ||
        redirectLocation.find("file:") == 0 ||
        redirectLocation.find("vbscript:") == 0) {
        NETWORK_LOG_DEBUG(logger_, "Rejecting dangerous protocol in redirect: " + redirectLocation);
        return false;
    }

    // 解析重定向URL以提取主机
    Url redirectUrl(redirectLocation);

    // 如果重定向URL有主机部分，验证它是否安全
    if (!redirectUrl.host().empty()) {
        // 检查是否是合法的主机名，防止SSRF攻击
        if (redirectUrl.host().length() > 255) {
            NETWORK_LOG_DEBUG(logger_, "Rejecting redirect with overly long hostname: " + redirectUrl.host());
            return false;
        }

        // 检查是否存在IP地址，如果是，验证是否为私有地址
        if (isIpAddress(redirectUrl.host())) {
            if (isPrivateAddress(redirectUrl.host())) {
                NETWORK_LOG_DEBUG(logger_, "Rejecting redirect to private IP address: " + redirectUrl.host());
                return false;
            }
        }
    }

    // 通常我们允许相同主机的重定向，但可以根据需要进行配置
    return true; // 为简单起见，当前允许所有非危险重定向
}

bool NetworkClient::isIpAddress(const std::string& host) {
    // 检查是否为IPv4或IPv6地址
    bool hasColon = host.find(':') != std::string::npos;
    bool hasDot = host.find('.') != std::string::npos;

    // IPv4 地址
    if (hasDot && !hasColon) {
        // 尝试解析为点分十进制格式
        std::istringstream iss(host);
        std::string segment;
        int dots = 0;
        while (std::getline(iss, segment, '.')) {
            dots++;
            if (dots > 4) return false;

            if (segment.length() == 0 || segment.length() > 3) return false;

            // 检查每个段是否只包含数字
            for (char c : segment) {
                if (!isdigit(c)) return false;
            }

            int num = std::stoi(segment);
            if (num < 0 || num > 255) return false;

            // 检查前导零（除了单独的"0"）
            if (segment.length() > 1 && segment[0] == '0') return false;
        }
        return dots == 4;
    }

    // IPv6 地址检测（简化版）
    if (hasColon) {
        // 这里是一个简化的IPv6检测，实际应更复杂
        return host.length() > 2 && host.length() < 40;
    }

    return false;
}

bool NetworkClient::isPrivateAddress(const std::string& ip) {
    // 检查是否为私有IP地址
    if (ip.substr(0, 4) == "10.") {
        return true;
    }
    if (ip.substr(0, 8) == "192.168.") {
        return true;
    }
    if (ip.length() >= 7 && ip.substr(0, 7) >= "172.16." && ip.substr(0, 7) <= "172.31.") {
        return true;
    }
    if (ip.substr(0, 4) == "127.") {  // localhost
        return true;
    }
    if (ip == "::1" || ip.substr(0, 2) == "::1:") {  // IPv6 localhost
        return true;
    }
    if (ip.substr(0, 3) == "fe8") {  // IPv6 link-local
        return true;
    }
    return false;
}

std::string FormBody::encode() const {
    std::ostringstream oss;
    bool first = true;
    for (const auto& [key, value] : data_) {
        if (!first) oss << "&";
        first = false;
        oss << key << "=" << value;
    }
    return oss.str();
}

MultipartBody::MultipartBody() {
    std::ostringstream oss;
    oss << "----Boundary" << std::time(nullptr) << std::rand();
    boundary_ = oss.str();
}

MultipartBody& MultipartBody::addPart(const std::string& name, const std::string& content,
                                     const std::string& contentType) {
    parts_.push_back({name, content});
    return *this;
}

MultipartBody& MultipartBody::addFile(const std::string& name, const std::string& filename,
                                     const std::vector<uint8_t>& content,
                                     const std::string& contentType) {
    parts_.push_back({name, std::make_pair(filename, content)});
    return *this;
}

std::string MultipartBody::encode() const {
    std::ostringstream oss;
    for (const auto& [name, value] : parts_) {
        oss << "--" << boundary_ << "\r\n";
        if (std::holds_alternative<std::string>(value)) {
            oss << "Content-Disposition: form-data; name=\"" << name << "\"\r\n";
            oss << "\r\n" << std::get<std::string>(value) << "\r\n";
        } else {
            const auto& file = std::get<std::pair<std::string, std::vector<uint8_t>>>(value);
            oss << "Content-Disposition: form-data; name=\"" << name << "\"; filename=\""
                << file.first << "\"\r\n";
            oss << "\r\n";
            oss.write(reinterpret_cast<const char*>(file.second.data()), file.second.size());
            oss << "\r\n";
        }
    }
    oss << "--" << boundary_ << "--\r\n";
    return oss.str();
}

}