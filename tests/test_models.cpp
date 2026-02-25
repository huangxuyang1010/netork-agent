#include <gtest/gtest.h>
#include "network_client.h"

using namespace network;

TEST(ModelsTest, UrlParsing) {
    Url url("https://example.com:8080/path?query=value");
    EXPECT_EQ(url.scheme(), "https");
    EXPECT_EQ(url.host(), "example.com");
    EXPECT_EQ(url.port(), 8080);
    EXPECT_EQ(url.path(), "/path");
    EXPECT_EQ(url.query(), "query=value");
}

TEST(ModelsTest, UrlToString) {
    Url url;
    url.scheme("https");
    url.host("example.com");
    url.port(443);
    url.path("/api");
    url.query("key=val");
    
    std::string result = url.toString();
    EXPECT_NE(result.find("https://example.com"), std::string::npos);
    EXPECT_NE(result.find("/api"), std::string::npos);
    EXPECT_NE(result.find("key=val"), std::string::npos);
}

TEST(ModelsTest, HeadersBasic) {
    Headers headers;
    headers.set("Content-Type", "application/json");
    headers.set("Accept", "application/json");
    
    EXPECT_EQ(headers.get("Content-Type"), "application/json");
    EXPECT_EQ(headers.get("Accept"), "application/json");
    EXPECT_EQ(headers.get("Not-Exist"), "");
    EXPECT_TRUE(headers.has("Content-Type"));
    EXPECT_FALSE(headers.has("Not-Exist"));
}

TEST(ModelsTest, HeadersCaseInsensitive) {
    Headers headers;
    headers.set("Content-Type", "text/html");
    
    EXPECT_EQ(headers.get("content-type"), "text/html");
    EXPECT_EQ(headers.get("CONTENT-TYPE"), "text/html");
}

TEST(ModelsTest, RequestBasic) {
    Request request("https://api.example.com/users");
    request.method(HttpMethod::POST);
    request.headers().set("Content-Type", "application/json");
    request.body(R"({"name": "test"})");
    
    EXPECT_EQ(request.method(), HttpMethod::POST);
    EXPECT_EQ(request.url().host(), "api.example.com");
    EXPECT_TRUE(request.hasBody());
}

TEST(ModelsTest, ResponseStatus) {
    Response response;
    response.statusCode(200);
    response.statusMessage("OK");
    
    EXPECT_TRUE(response.isSuccessful());
    EXPECT_EQ(response.statusCode(), 200);
    
    response.statusCode(404);
    EXPECT_FALSE(response.isSuccessful());
    EXPECT_FALSE(response.isRedirect());
    
    response.statusCode(302);
    EXPECT_TRUE(response.isRedirect());
}
