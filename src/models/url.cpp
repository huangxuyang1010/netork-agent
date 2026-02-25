#include "../models/url.h"
#include <sstream>

namespace network {

static bool startsWith(const std::string& str, const std::string& prefix) {
    return str.size() >= prefix.size() && 
           str.compare(0, prefix.size(), prefix) == 0;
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
            port_ = std::stoi(hostPart.substr(portPos + 1));
        } else {
            host_ = hostPart;
            port_ = (scheme_ == "https") ? 443 : 80;
        }
        
        size_t queryPos = path_.find('?');
        if (queryPos != std::string::npos) {
            query_ = path_.substr(queryPos + 1);
            path_ = path_.substr(0, queryPos);
        }
    }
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

}
