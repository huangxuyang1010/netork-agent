#ifndef NETWORK_STORAGE_FILE_COOKIE_STORE_H
#define NETWORK_STORAGE_FILE_COOKIE_STORE_H

#include <memory>
#include <vector>
#include <mutex>
#include <string>

#include "cookie_store.h"

namespace network {

class FileCookieStore : public CookieStore {
public:
    explicit FileCookieStore(const std::string& filePath);
    ~FileCookieStore() override;
    
    std::vector<Cookie> getCookies() override;
    void setCookie(const Cookie& cookie) override;
    void setCookies(const std::vector<Cookie>& cookies) override;
    void clearCookies() override;
    void clearExpiredCookies() override;
    
    void loadFromFile();
    void saveToFile();
    
private:
    std::string filePath_;
    std::vector<Cookie> cookies_;
    std::mutex mutex_;
    bool needsFlush_ = false;
    
    bool acquireLock(bool write);
    void releaseLock();
    int lockFile_ = -1;
};

}

#endif
