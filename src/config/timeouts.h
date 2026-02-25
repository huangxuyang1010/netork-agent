#ifndef NETWORK_CONFIG_TIMEOUTS_H
#define NETWORK_CONFIG_TIMEOUTS_H
#include <chrono>

namespace network {

class Timeouts {
public:
    Timeouts() = default;
    
    std::chrono::milliseconds connectTimeout() const { return connectTimeout_; }
    std::chrono::milliseconds readTimeout() const { return readTimeout_; }
    std::chrono::milliseconds writeTimeout() const { return writeTimeout_; }
    std::chrono::milliseconds callTimeout() const { return callTimeout_; }
    
    Timeouts& connectTimeout(std::chrono::milliseconds t) { connectTimeout_ = t; return *this; }
    Timeouts& readTimeout(std::chrono::milliseconds t) { readTimeout_ = t; return *this; }
    Timeouts& writeTimeout(std::chrono::milliseconds t) { writeTimeout_ = t; return *this; }
    Timeouts& callTimeout(std::chrono::milliseconds t) { callTimeout_ = t; return *this; }
    
private:
    std::chrono::milliseconds connectTimeout_{30000};
    std::chrono::milliseconds readTimeout_{30000};
    std::chrono::milliseconds writeTimeout_{30000};
    std::chrono::milliseconds callTimeout_{0};
};

}

#endif
