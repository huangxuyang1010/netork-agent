#ifndef NETWORK_MODELS_COOKIE_H
#define NETWORK_MODELS_COOKIE_H

#include <string>
#include <vector>
#include <chrono>

namespace network {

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

}

#endif
