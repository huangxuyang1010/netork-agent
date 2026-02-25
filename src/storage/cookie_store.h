#ifndef NETWORK_STORAGE_COOKIE_STORE_H
#define NETWORK_STORAGE_COOKIE_STORE_H

#include <memory>
#include <vector>

namespace network {

struct Cookie;

class CookieStore {
public:
    virtual ~CookieStore() = default;
    virtual std::vector<Cookie> getCookies() = 0;
    virtual void setCookie(const Cookie& cookie) = 0;
    virtual void setCookies(const std::vector<Cookie>& cookies) = 0;
    virtual void clearCookies() = 0;
    virtual void clearExpiredCookies() = 0;
};

using CookieStorePtr = std::shared_ptr<CookieStore>;

}

#endif
