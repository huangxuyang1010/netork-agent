#ifndef NETWORK_INTERCEPTORS_LOGGING_INTERCEPTOR_H
#define NETWORK_INTERCEPTORS_LOGGING_INTERCEPTOR_H

#include <functional>

#include "interceptor.h"

namespace network {

class LoggingInterceptor : public Interceptor {
public:
    using Logger = std::function<void(const std::string&)>;
    
    explicit LoggingInterceptor(Logger logger = nullptr);
    Response intercept(Chain& chain) override;
    
    void setLogger(Logger logger) { logger_ = std::move(logger); }
    
private:
    Logger logger_;
};

}

#endif
