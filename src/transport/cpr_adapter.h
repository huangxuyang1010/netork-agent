#ifndef NETWORK_TRANSPORT_CPR_ADAPTER_H
#define NETWORK_TRANSPORT_CPR_ADAPTER_H

#include <memory>

#include "http_client.h"

namespace network {

class CprAdapter : public HttpClient {
public:
    CprAdapter();
    ~CprAdapter() override;
    
    Response send(const Request& request) override;
    void configureTimeouts(const Timeouts& timeouts) override;
    void configureProxy(const Proxy& proxy) override;
    void configureSsl(const SslConfig& sslConfig) override;
    void configureCookies(CookieStore* cookieStore) override;
    
private:
    class Impl;
    std::unique_ptr<Impl> impl_;
};

}

#endif
