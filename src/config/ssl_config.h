#ifndef NETWORK_CONFIG_SSL_CONFIG_H
#define NETWORK_CONFIG_SSL_CONFIG_H

#include <string>

namespace network {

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

}

#endif
