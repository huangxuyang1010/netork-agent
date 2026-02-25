/*
 * Objective-C++ wrapper for iOS Swift/Objective-C interface to the unified network library
 * This allows iOS apps to use the C++ network library via Swift or Objective-C
 */

#import <Foundation/Foundation.h>
#include "unified_network_interface.h"

// Define the interface for Swift/Objective-C

@protocol HttpResponseDelegate <NSObject>
- (void)onSuccess:(NSData *)data responseHeaders:(NSDictionary *)headers statusCode:(NSInteger)statusCode;
- (void)onFailure:(NSError *)error;
@end

@interface NetworkClient : NSObject

// Initialize the network client
- (instancetype)init;

// Synchronous request methods
- (NSData *)performGet:(NSString *)url headers:(NSDictionary *)headers error:(NSError **)error;
- (NSData *)performPost:(NSString *)url headers:(NSDictionary *)headers body:(NSData *)body error:(NSError **)error;
- (NSData *)performPut:(NSString *)url headers:(NSDictionary *)headers body:(NSData *)body error:(NSError **)error;
- (NSData *)performDelete:(NSString *)url headers:(NSDictionary *)headers error:(NSError **)error;

// Asynchronous request methods
- (void)performGet:(NSString *)url headers:(NSDictionary *)headers delegate:(id<HttpResponseDelegate>)delegate;
- (void)performPost:(NSString *)url headers:(NSDictionary *)headers body:(NSData *)body delegate:(id<HttpResponseDelegate>)delegate;
- (void)performPut:(NSString *)url headers:(NSDictionary *)headers body:(NSData *)body delegate:(id<HttpResponseDelegate>)delegate;
- (void)performDelete:(NSString *)url headers:(NSDictionary *)headers delegate:(id<HttpResponseDelegate>)delegate;

// Configuration methods
- (void)setTimeoutsConnect:(NSInteger)connectMs read:(NSInteger)readMs write:(NSInteger)writeMs;
- (void)setProxyHost:(NSString *)host port:(NSInteger)port username:(NSString *)username password:(NSString *)password;
- (void)setSSLVerifyPeer:(BOOL)verifyPeer verifyHost:(BOOL)verifyHost;

// Cookie methods
- (void)setCookieWithName:(NSString *)name value:(NSString *)value domain:(NSString *)domain path:(NSString *)path;
- (NSString *)getCookieValueWithName:(NSString *)name;
- (void)enableCookiePersistenceToFile:(NSString *)filePath;

// Utility methods
- (NSString *)getVersion;

@end

@implementation NetworkClient {
    network_client_handle_t _clientHandle;
}

- (instancetype)init {
    self = [super init];
    if (self) {
        // Initialize the network library if not already done
        static dispatch_once_t onceToken;
        dispatch_once(&onceToken, ^{
            network_init();
        });

        // Create a client instance
        _clientHandle = network_create_client();
        if (!_clientHandle) {
            [NSException raise:@"NetworkClientInitializationFailed"
                        format:@"Failed to create network client instance"];
            return nil;
        }
    }
    return self;
}

- (void)dealloc {
    if (_clientHandle) {
        network_destroy_client(_clientHandle);
        _clientHandle = NULL;
    }
}

#pragma mark - Synchronous Request Methods

- (NSData *)performGet:(NSString *)url headers:(NSDictionary *)headers error:(NSError **)error {
    return [self performRequestWithMethod:HTTP_GET url:url headers:headers body:nil error:error];
}

- (NSData *)performPost:(NSString *)url headers:(NSDictionary *)headers body:(NSData *)body error:(NSError **)error {
    return [self performRequestWithMethod:HTTP_POST url:url headers:headers body:body error:error];
}

- (NSData *)performPut:(NSString *)url headers:(NSDictionary *)headers body:(NSData *)body error:(NSError **)error {
    return [self performRequestWithMethod:HTTP_PUT url:url headers:headers body:body error:error];
}

- (NSData *)performDelete:(NSString *)url headers:(NSDictionary *)headers error:(NSError **)error {
    return [self performRequestWithMethod:HTTP_DELETE url:url headers:headers body:nil error:error];
}

- (NSData *)performRequestWithMethod:(http_method_t)method
                                  url:(NSString *)url
                               headers:(NSDictionary *)headers
                                  body:(NSData *)body
                                 error:(NSError **)error {

    if (!url) {
        if (error) {
            *error = [NSError errorWithDomain:@"NetworkClientError"
                                         code:-1
                                     userInfo:@{NSLocalizedDescriptionKey: @"URL is required"}];
        }
        return nil;
    }

    // Convert NSString to C string
    const char* urlCStr = [url UTF8String];

    // Convert headers to JSON string
    NSData* headersJsonData = [NSJSONSerialization dataWithJSONObject:headers
                                                               options:0
                                                                 error:nil];
    NSString* headersJson = [[NSString alloc] initWithData:headersJsonData encoding:NSUTF8StringEncoding];
    const char* headersJsonCStr = headersJson ? [headersJson UTF8String] : nullptr;

    // Prepare body data
    const char* bodyCStr = nullptr;
    int bodyLen = 0;
    if (body) {
        bodyCStr = reinterpret_cast<const char*>([body bytes]);
        bodyLen = static_cast<int>([body length]);
    }

    // Prepare response structure
    http_response_info_t responseInfo;

    // Perform the request
    network_result_t result = network_perform_request(
        _clientHandle,
        method,
        urlCStr,
        headersJsonCStr,
        bodyCStr,
        bodyLen,
        &responseInfo
    );

    // Handle result
    if (result != NETWORK_SUCCESS) {
        if (error) {
            NSString* errorMessage = [NSString stringWithFormat:@"Network request failed with code: %d", (int)result];
            *error = [NSError errorWithDomain:@"NetworkClientError"
                                         code:result
                                     userInfo:@{NSLocalizedDescriptionKey: errorMessage}];
        }
        network_free_response(&responseInfo);
        return nil;
    }

    // Extract response data
    NSData* responseData = nil;
    if (responseInfo.status_code >= 200 && responseInfo.status_code < 300) {
        // In a real implementation, we would have access to the response body
        // For now, returning an empty data object
        responseData = [NSData data];
    } else {
        if (error) {
            NSString* errorMessage = [NSString stringWithFormat:@"HTTP error: %d - %@",
                                      responseInfo.status_code,
                                      @(responseInfo.status_message ? responseInfo.status_message : "Unknown error")];
            *error = [NSError errorWithDomain:@"NetworkClientError"
                                         code:responseInfo.status_code
                                     userInfo:@{NSLocalizedDescriptionKey: errorMessage}];
        }
    }

    // Clean up response
    network_free_response(&responseInfo);

    return responseData;
}

#pragma mark - Asynchronous Request Methods

- (void)performGet:(NSString *)url headers:(NSDictionary *)headers delegate:(id<HttpResponseDelegate>)delegate {
    [self performRequestAsyncWithMethod:HTTP_GET url:url headers:headers body:nil delegate:delegate];
}

- (void)performPost:(NSString *)url headers:(NSDictionary *)headers body:(NSData *)body delegate:(id<HttpResponseDelegate>)delegate {
    [self performRequestAsyncWithMethod:HTTP_POST url:url headers:headers body:body delegate:delegate];
}

- (void)performPut:(NSString *)url headers:(NSDictionary *)headers body:(NSData *)body delegate:(id<HttpResponseDelegate>)delegate {
    [self performRequestAsyncWithMethod:HTTP_PUT url:url headers:headers body:body delegate:delegate];
}

- (void)performDelete:(NSString *)url headers:(NSDictionary *)headers delegate:(id<HttpResponseDelegate>)delegate {
    [self performRequestAsyncWithMethod:HTTP_DELETE url:url headers:headers body:nil delegate:delegate];
}

- (void)performRequestAsyncWithMethod:(http_method_t)method
                                  url:(NSString *)url
                               headers:(NSDictionary *)headers
                                  body:(NSData *)body
                              delegate:(id<HttpResponseDelegate>)delegate {

    if (!url || !delegate) {
        NSLog(@"URL and delegate are required for async requests");
        return;
    }

    // Convert NSString to C string
    const char* urlCStr = [url UTF8String];

    // Convert headers to JSON string
    NSData* headersJsonData = [NSJSONSerialization dataWithJSONObject:headers
                                                               options:0
                                                                 error:nil];
    NSString* headersJson = [[NSString alloc] initWithData:headersJsonData encoding:NSUTF8StringEncoding];
    const char* headersJsonCStr = headersJson ? [headersJson UTF8String] : nullptr;

    // Prepare body data
    const char* bodyCStr = nullptr;
    int bodyLen = 0;
    if (body) {
        bodyCStr = reinterpret_cast<const char*>([body bytes]);
        bodyLen = static_cast<int>([body length]);
    }

    // Store delegate reference for the callback
    __block id<HttpResponseDelegate> blockDelegate = delegate;

    // Callback function that will be called when the request completes
    auto callback = [](network_result_t result, const http_response_info_t* response, void* userData) {
        // In a real implementation, we would need to properly handle the callback context
        // This is a simplified version for demonstration
        dispatch_async(dispatch_get_main_queue(), ^{
            // Cast userData back to our context object
            // In a real implementation, we would pass the delegate as userData
            // For now, this is just a placeholder
        });
    };

    network_request_handle_t requestHandle;
    network_result_t result = network_perform_request_async(
        _clientHandle,
        method,
        urlCStr,
        headersJsonCStr,
        bodyCStr,
        bodyLen,
        callback,
        nullptr,  // Pass the delegate as userData in real implementation
        &requestHandle
    );

    if (result != NETWORK_SUCCESS) {
        NSError* error = [NSError errorWithDomain:@"NetworkClientError"
                                           code:result
                                       userInfo:@{NSLocalizedDescriptionKey: @"Failed to initiate async request"}];
        [delegate onFailure:error];
    }
}

#pragma mark - Configuration Methods

- (void)setTimeoutsConnect:(NSInteger)connectMs read:(NSInteger)readMs write:(NSInteger)writeMs {
    network_set_timeouts(_clientHandle,
                         static_cast<int>(connectMs),
                         static_cast<int>(readMs),
                         static_cast<int>(writeMs));
}

- (void)setProxyHost:(NSString *)host port:(NSInteger)port username:(NSString *)username password:(NSString *)password {
    const char* hostCStr = [host UTF8String];
    const char* usernameCStr = username ? [username UTF8String] : nullptr;
    const char* passwordCStr = password ? [password UTF8String] : nullptr;

    network_set_proxy(_clientHandle, hostCStr, static_cast<int>(port), usernameCStr, passwordCStr);
}

- (void)setSSLVerifyPeer:(BOOL)verifyPeer verifyHost:(BOOL)verifyHost {
    network_set_ssl_verify(_clientHandle, verifyPeer, verifyHost);
}

#pragma mark - Cookie Methods

- (void)setCookieWithName:(NSString *)name value:(NSString *)value domain:(NSString *)domain path:(NSString *)path {
    const char* nameCStr = [name UTF8String];
    const char* valueCStr = [value UTF8String];
    const char* domainCStr = domain ? [domain UTF8String] : "";
    const char* pathCStr = path ? [path UTF8String] : "/";

    network_set_cookie(_clientHandle, nameCStr, valueCStr, domainCStr, pathCStr);
}

- (NSString *)getCookieValueWithName:(NSString *)name {
    const char* nameCStr = [name UTF8String];
    char* cookieValue = network_get_cookie(_clientHandle, nameCStr);

    NSString* result = nil;
    if (cookieValue) {
        result = [NSString stringWithUTF8String:cookieValue];
        free(cookieValue);
    }

    return result;
}

- (void)enableCookiePersistenceToFile:(NSString *)filePath {
    const char* filePathCStr = [filePath UTF8String];
    network_enable_cookie_persistence(_clientHandle, filePathCStr);
}

#pragma mark - Utility Methods

- (NSString *)getVersion {
    const char* version = network_get_version();
    return [NSString stringWithUTF8String:version];
}

@end