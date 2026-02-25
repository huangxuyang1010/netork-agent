#include "interceptors/logging_interceptor.h"

#include "core/chain.h"
#include "models/models.h"

#include <iostream>
#include <chrono>

namespace network {

LoggingInterceptor::LoggingInterceptor(std::shared_ptr<Logger> logger) : logger_(logger) {
    if (!logger_) {
        logger_ = Logger::getInstance("NetworkClient.LoggingInterceptor");
    }
}

Response LoggingInterceptor::intercept(Chain& chain) {
    auto& request = chain.request();
    NETWORK_LOG_DEBUG(logger_, "Sending request: " + request.url().toString() + " [" + methodToString(request.method()) + "]");

    auto startTime = std::chrono::steady_clock::now();
    Response response = chain.proceed(request);
    auto endTime = std::chrono::steady_clock::now();

    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime).count();
    NETWORK_LOG_DEBUG(logger_, "Received response: " + std::to_string(response.statusCode()) +
                                " in " + std::to_string(duration) + "ms");

    return response;
}

}
