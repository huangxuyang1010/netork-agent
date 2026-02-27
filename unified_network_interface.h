/*
 * Unified Network Interface Description
 * Defines a C-compatible interface that can be used from multiple languages
 * including Java/Kotlin (Android), Swift/Objective-C (iOS), and others
 */

#ifndef UNIFIED_NETWORK_INTERFACE_H
#define UNIFIED_NETWORK_INTERFACE_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

// Response codes
typedef enum {
    NETWORK_SUCCESS = 0,
    NETWORK_ERROR_TIMEOUT,
    NETWORK_ERROR_CONNECTION_FAILED,
    NETWORK_ERROR_SSL,
    NETWORK_ERROR_CANCELLED,
    NETWORK_ERROR_UNKNOWN
} network_result_t;

// HTTP methods
typedef enum {
    HTTP_GET = 0,
    HTTP_POST,
    HTTP_PUT,
    HTTP_DELETE,
    HTTP_PATCH,
    HTTP_HEAD,
    HTTP_OPTIONS
} http_method_t;

// HTTP response information structure
typedef struct {
    int status_code;
    char* status_message;
    char* url;
    long elapsed_ms;
    char** headers_keys;    // Array of header names
    char** headers_values;  // Array of header values
    int headers_count;
    char* body_string;      // Response body as string
    uint8_t* body_bytes;    // Response body as bytes
    int body_size;          // Size of response body
} http_response_info_t;

// Callback function type for async requests
typedef void (*network_callback_t)(network_result_t result, const http_response_info_t* response, void* user_data);

// Client handle
typedef void* network_client_handle_t;

// Request handle
typedef void* network_request_handle_t;

// Initialize the network library (call once at application startup)
network_result_t network_init();

// Cleanup the network library (call once at application shutdown)
network_result_t network_cleanup();

// Create a new network client instance
network_client_handle_t network_create_client();

// Destroy a network client instance
network_result_t network_destroy_client(network_client_handle_t client);

// Set timeout configuration for a client
network_result_t network_set_timeouts(network_client_handle_t client,
                                    int connect_timeout_ms,
                                    int read_timeout_ms,
                                    int write_timeout_ms);

// Set proxy configuration for a client
network_result_t network_set_proxy(network_client_handle_t client,
                                 const char* host,
                                 int port,
                                 const char* username,
                                 const char* password);

// Set SSL configuration for a client
network_result_t network_set_ssl_verify(network_client_handle_t client,
                                      bool verify_peer,
                                      bool verify_host);

// Perform a synchronous HTTP request
network_result_t network_perform_request(network_client_handle_t client,
                                       http_method_t method,
                                       const char* url,
                                       const char* headers_json,  // JSON string of headers
                                       const char* body,          // Request body
                                       int body_len,              // Length of body (-1 for null-terminated)
                                       http_response_info_t* out_response);

// Perform an asynchronous HTTP request
network_result_t network_perform_request_async(network_client_handle_t client,
                                             http_method_t method,
                                             const char* url,
                                             const char* headers_json,
                                             const char* body,
                                             int body_len,
                                             network_callback_t callback,
                                             void* user_data,
                                             network_request_handle_t* out_request);

// Cancel an ongoing async request
network_result_t network_cancel_request(network_request_handle_t request);

// Free response information
void network_free_response(http_response_info_t* response);

// Get response body as string (caller must free the returned string)
char* network_get_response_body_string(const http_response_info_t* response);

// Get response body as bytes (caller must free the returned data and set length)
uint8_t* network_get_response_body_bytes(const http_response_info_t* response, int* out_length);

// Set cookie for a specific domain/path
network_result_t network_set_cookie(network_client_handle_t client,
                                  const char* name,
                                  const char* value,
                                  const char* domain,
                                  const char* path);

// Get cookie value by name
char* network_get_cookie(network_client_handle_t client,
                        const char* name);

// Clear all cookies
network_result_t network_clear_cookies(network_client_handle_t client);

// Enable/disable cookie persistence to file
network_result_t network_enable_cookie_persistence(network_client_handle_t client,
                                                 const char* file_path);

// Add request interceptor (for logging, authentication, etc.)
network_result_t network_add_interceptor(network_client_handle_t client,
                                       const char* name,
                                       network_callback_t interceptor_fn);

// Perform basic authentication setup
network_result_t network_set_basic_auth(network_client_handle_t client,
                                      const char* username,
                                      const char* password);

// Get library version information
const char* network_get_version();

// Enable detailed logging
network_result_t network_enable_logging(bool enabled,
                                      void (*log_callback)(int level, const char* tag, const char* message));

#ifdef __cplusplus
}
#endif

#endif /* UNIFIED_NETWORK_INTERFACE_H */