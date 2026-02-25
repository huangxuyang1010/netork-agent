#ifndef NETWORK_INTERCEPTORS_INTERCEPTOR_H
#define NETWORK_INTERCEPTORS_INTERCEPTOR_H

#include <memory>

namespace network {

class Chain;
class Response;

class Interceptor {
public:
    virtual ~Interceptor() = default;
    virtual Response intercept(Chain& chain) = 0;
};

using InterceptorPtr = std::shared_ptr<Interceptor>;

}

#endif
