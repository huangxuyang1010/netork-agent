#include "models/cookie.h"

#include <sstream>
#include <chrono>
#include <string>
#include <vector>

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
    
    if (fields.size() >= 7) {
        cookie.domain = fields[0];
        cookie.path = fields[2];
        cookie.secure = (fields[3] == "TRUE");
        cookie.expiresAt = std::stoll(fields[4]);
        cookie.name = fields[5];
        cookie.value = fields[6];
        cookie.hostOnly = !startsWith(cookie.domain, ".");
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

}
