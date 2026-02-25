#include "interceptors/logging_interceptor.h"

#include "core/chain.h"
#include "models/models.h"

#include <iostream>
#include <chrono>

namespace network {

LoggingInterceptor::LoggingInterceptor(Logger logger) : logger_(logger) {
    if (!logger_) {
        logger_ = [](const std::string& msg) { std::cout << msg << std::endl; };
    }
}

Response LoggingInterceptor::intercept(Chain& chain) {
    auto& request = chain.request();
    logger_("Sending request: " + request.url().toString() + " [" + methodToString(request.method()) + "]");
    
    auto startTime = std::chrono::steady_clock::now();
    Response response = chain.proceed(request);
    auto endTime = std::chrono::steady_clock::now();
    
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime).count();
    logger_("Received response: " + std::to_string(response.statusCode()) + " in " + std::to_string(duration) + "ms");
    
    return response;
}

}
