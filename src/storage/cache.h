#ifndef NETWORK_STORAGE_CACHE_H
#define NETWORK_STORAGE_CACHE_H

#include <memory>
#include <optional>

namespace network {

class Request;
class Response;

class Cache {
public:
    virtual ~Cache() = default;
    virtual std::optional<Response> get(const Request& request) = 0;
    virtual void put(const Request& request, const Response& response) = 0;
    virtual void invalidate(const Request& request) = 0;
    virtual void clear() = 0;
};

using CachePtr = std::shared_ptr<Cache>;

}

#endif
