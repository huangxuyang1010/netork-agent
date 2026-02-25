#include "interceptors/retry_interceptor.h"

#include "core/chain.h"

#include <thread>
#include <chrono>

namespace network {

RetryInterceptor::RetryInterceptor(int maxRetries, int retryDelayMs)
    : maxRetries_(maxRetries), retryDelayMs_(retryDelayMs) {}

Response RetryInterceptor::intercept(Chain& chain) {
    int attempts = 0;
    while (true) {
        try {
            Response response = chain.proceed(chain.request());
            if (response.statusCode() >= 500 && attempts < maxRetries_) {
                attempts++;
                std::this_thread::sleep_for(std::chrono::milliseconds(retryDelayMs_));
                continue;
            }
            return response;
        } catch (const std::exception& e) {
            if (attempts < maxRetries_) {
                attempts++;
                std::this_thread::sleep_for(std::chrono::milliseconds(retryDelayMs_));
            } else {
                throw;
            }
        }
    }
}

}
