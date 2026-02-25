#ifndef NETWORK_CONFIG_PROXY_H
#define NETWORK_CONFIG_PROXY_H

#include <string>

namespace network {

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

}

#endif
