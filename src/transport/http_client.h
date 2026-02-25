#ifndef NETWORK_TRANSPORT_HTTP_CLIENT_H
#define NETWORK_TRANSPORT_HTTP_CLIENT_H

#include <memory>

namespace network {

class Request;
class Response;
class Timeouts;
class Proxy;
class SslConfig;
class CookieStore;

class HttpClient {
public:
    virtual ~HttpClient() = default;
    virtual Response send(const Request& request) = 0;
    virtual void configureTimeouts(const Timeouts& timeouts) = 0;
    virtual void configureProxy(const Proxy& proxy) = 0;
    virtual void configureSsl(const SslConfig& sslConfig) = 0;
    virtual void configureCookies(CookieStore* cookieStore) = 0;
};

using HttpClientPtr = std::shared_ptr<HttpClient>;

}

#endif
