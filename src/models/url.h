#ifndef NETWORK_MODELS_URL_H
#define NETWORK_MODELS_URL_H

#include <string>

namespace network {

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
    
    bool isHttps() const { return scheme_ == "https"; }
    
private:
    std::string scheme_;
    std::string host_;
    int port_ = 80;
    std::string path_;
    std::string query_;
};

}

#endif
