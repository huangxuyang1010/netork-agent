#ifndef NETWORK_INTERCEPTORS_RETRY_INTERCEPTOR_H
#define NETWORK_INTERCEPTORS_RETRY_INTERCEPTOR_H

#include "interceptor.h"

namespace network {

class RetryInterceptor : public Interceptor {
public:
    RetryInterceptor(int maxRetries = 3, int retryDelayMs = 1000);
    
    Response intercept(Chain& chain) override;

private:
    int maxRetries_;
    int retryDelayMs_;
};

}

#endif
