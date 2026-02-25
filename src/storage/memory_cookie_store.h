#ifndef NETWORK_STORAGE_MEMORY_COOKIE_STORE_H
#define NETWORK_STORAGE_MEMORY_COOKIE_STORE_H

#include <memory>
#include <vector>
#include <mutex>

#include "cookie_store.h"

namespace network {

class MemoryCookieStore : public CookieStore {
public:
    MemoryCookieStore() = default;
    
    std::vector<Cookie> getCookies() override;
    void setCookie(const Cookie& cookie) override;
    void setCookies(const std::vector<Cookie>& cookies) override;
    void clearCookies() override;
    void clearExpiredCookies() override;
    
private:
    std::vector<Cookie> cookies_;
    std::mutex mutex_;
};

}

#endif
