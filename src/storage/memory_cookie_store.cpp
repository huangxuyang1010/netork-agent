#include "storage/memory_cookie_store.h"

#include <algorithm>
#include <vector>

namespace network {

std::vector<Cookie> MemoryCookieStore::getCookies() {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<Cookie> result;
    for (const auto& cookie : cookies_) {
        if (!cookie.isExpired()) {
            result.push_back(cookie);
        }
    }
    return result;
}

void MemoryCookieStore::setCookie(const Cookie& cookie) {
    std::lock_guard<std::mutex> lock(mutex_);
    cookies_.push_back(cookie);
}

void MemoryCookieStore::setCookies(const std::vector<Cookie>& newCookies) {
    std::lock_guard<std::mutex> lock(mutex_);
    cookies_ = newCookies;
}

void MemoryCookieStore::clearCookies() {
    std::lock_guard<std::mutex> lock(mutex_);
    cookies_.clear();
}

void MemoryCookieStore::clearExpiredCookies() {
    std::lock_guard<std::mutex> lock(mutex_);
    cookies_.erase(
        std::remove_if(cookies_.begin(), cookies_.end(), 
            [](const Cookie& c) { return c.isExpired(); }),
        cookies_.end()
    );
}

}
