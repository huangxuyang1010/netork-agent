#ifndef NETWORK_INTERCEPTORS_LOGGING_INTERCEPTOR_H
#define NETWORK_INTERCEPTORS_LOGGING_INTERCEPTOR_H

#include <functional>
#include <memory>

#include "interceptor.h"
#include "../utils/logger.h"

namespace network {

class LoggingInterceptor : public Interceptor {
public:
    explicit LoggingInterceptor(std::shared_ptr<Logger> logger = nullptr);
    Response intercept(Chain& chain) override;

    void setLogger(std::shared_ptr<Logger> logger) { logger_ = logger; }
    std::shared_ptr<Logger> getLogger() const { return logger_; }

private:
    std::shared_ptr<Logger> logger_;
};

}

#endif
