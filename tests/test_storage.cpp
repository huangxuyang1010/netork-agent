#include <gtest/gtest.h>
#include "network_client.h"
#include <fstream>

using namespace network;

TEST(StorageTest, CookieModel) {
    Cookie cookie;
    cookie.name = "session_id";
    cookie.value = "abc123";
    cookie.domain = ".example.com";
    cookie.path = "/";
    cookie.expiresAt = 0;
    cookie.secure = false;
    cookie.httpOnly = true;
    
    EXPECT_FALSE(cookie.isExpired());
    EXPECT_TRUE(cookie.matches("api.example.com", "/", false));
    EXPECT_FALSE(cookie.matches("other.com", "/", false));
    
    std::string format = cookie.toNetscapeFormat();
    EXPECT_NE(format.find("session_id"), std::string::npos);
}

TEST(StorageTest, CookieModelExpired) {
    Cookie cookie;
    cookie.name = "expired";
    cookie.value = "value";
    cookie.domain = ".example.com";
    cookie.path = "/";
    cookie.expiresAt = 1;
    
    EXPECT_TRUE(cookie.isExpired());
}

TEST(StorageTest, CookieFromNetscapeLine) {
    std::string line = ".example.com\tTRUE\t/\tFALSE\t0\tsession_id\tabc123";
    Cookie cookie = Cookie::fromNetscapeLine(line);
    
    EXPECT_EQ(cookie.name, "session_id");
    EXPECT_EQ(cookie.value, "abc123");
    EXPECT_EQ(cookie.domain, ".example.com");
    EXPECT_EQ(cookie.path, "/");
    EXPECT_TRUE(cookie.secure);
}

TEST(StorageTest, MemoryCookieStore) {
    auto store = std::make_shared<MemoryCookieStore>();
    
    Cookie cookie;
    cookie.name = "test";
    cookie.value = "value";
    cookie.domain = "example.com";
    cookie.path = "/";
    
    store->setCookie(cookie);
    
    auto cookies = store->getCookies();
    EXPECT_EQ(cookies.size(), 1);
    EXPECT_EQ(cookies[0].name, "test");
    
    store->clearCookies();
    cookies = store->getCookies();
    EXPECT_EQ(cookies.size(), 0);
}

TEST(StorageTest, MemoryCookieStoreMultiple) {
    auto store = std::make_shared<MemoryCookieStore>();
    
    for (int i = 0; i < 5; i++) {
        Cookie cookie;
        cookie.name = "cookie" + std::to_string(i);
        cookie.value = "value" + std::to_string(i);
        cookie.domain = "example.com";
        cookie.path = "/";
        store->setCookie(cookie);
    }
    
    auto cookies = store->getCookies();
    EXPECT_EQ(cookies.size(), 5);
    
    store->clearExpiredCookies();
    cookies = store->getCookies();
    EXPECT_EQ(cookies.size(), 5);
}

TEST(StorageTest, FileCookieStoreBasic) {
    std::string testFile = "/tmp/test_cookie_store.txt";
    
    {
        auto store = std::make_shared<FileCookieStore>(testFile);
        
        Cookie cookie;
        cookie.name = "session";
        cookie.value = "xyz789";
        cookie.domain = ".test.com";
        cookie.path = "/";
        
        store->setCookie(cookie);
        store->saveToFile();
    }
    
    {
        auto store = std::make_shared<FileCookieStore>(testFile);
        auto cookies = store->getCookies();
        
        EXPECT_EQ(cookies.size(), 1);
        EXPECT_EQ(cookies[0].name, "session");
    }
    
    std::remove(testFile.c_str());
}

TEST(StorageTest, FileCookieStoreClear) {
    std::string testFile = "/tmp/test_cookie_clear.txt";
    
    auto store = std::make_shared<FileCookieStore>(testFile);
    
    Cookie cookie;
    cookie.name = "temp";
    cookie.value = "data";
    cookie.domain = "test.com";
    cookie.path = "/";
    store->setCookie(cookie);
    store->saveToFile();
    
    store->clearCookies();
    auto cookies = store->getCookies();
    EXPECT_EQ(cookies.size(), 0);
    
    std::remove(testFile.c_str());
}
