/*
 * C++ Implementation of the Unified Network Interface
 * Bridges the C interface to the underlying C++ Network Client
 */

#include "unified_network_interface.h"
#include "network_client.h"
#include <thread>
#include <functional>
#include <atomic>
#include <map>
#include <mutex>

// Internal mapping from C handles to C++ objects
static std::map<network_client_handle_t, std::shared_ptr<network::NetworkClient>> client_map;
static std::map<network_request_handle_t, std::shared_ptr<network::Call>> request_map;
static std::mutex map_mutex;

// Static client for default operations
static std::shared_ptr<network::NetworkClient> default_client = nullptr;
static std::once_flag init_flag;

// Helper function to convert C method to C++ method
network::HttpMethod c_to_cpp_method(http_method_t method) {
    switch(method) {
        case HTTP_GET: return network::HttpMethod::GET;
        case HTTP_POST: return network::HttpMethod::POST;
        case HTTP_PUT: return network::HttpMethod::PUT;
        case HTTP_DELETE: return network::HttpMethod::DELETE;
        case HTTP_PATCH: return network::HttpMethod::PATCH;
        case HTTP_HEAD: return network::HttpMethod::HEAD;
        case HTTP_OPTIONS: return network::HttpMethod::OPTIONS;
        default: return network::HttpMethod::GET;
    }
}

// Helper function to convert C++ method to C method
http_method_t cpp_to_c_method(network::HttpMethod method) {
    switch(method) {
        case network::HttpMethod::GET: return HTTP_GET;
        case network::HttpMethod::POST: return HTTP_POST;
        case network::HttpMethod::PUT: return HTTP_PUT;
        case network::HttpMethod::DELETE: return HTTP_DELETE;
        case network::HttpMethod::PATCH: return HTTP_PATCH;
        case network::HttpMethod::HEAD: return HTTP_HEAD;
        case network::HttpMethod::OPTIONS: return HTTP_OPTIONS;
        default: return HTTP_GET;
    }
}

network_result_t network_init() {
    std::call_once(init_flag, []() {
        default_client = std::make_shared<network::NetworkClient>();
    });
    return NETWORK_SUCCESS;
}

network_result_t network_cleanup() {
    std::lock_guard<std::mutex> lock(map_mutex);
    client_map.clear();
    request_map.clear();
    default_client.reset();
    return NETWORK_SUCCESS;
}

network_client_handle_t network_create_client() {
    auto client = std::make_shared<network::NetworkClient>();
    network_client_handle_t handle = static_cast<network_client_handle_t>(client.get());

    std::lock_guard<std::mutex> lock(map_mutex);
    client_map[handle] = client;

    return handle;
}

network_result_t network_destroy_client(network_client_handle_t client) {
    if (!client) {
        return NETWORK_ERROR_UNKNOWN;
    }

    std::lock_guard<std::mutex> lock(map_mutex);
    auto it = client_map.find(client);
    if (it != client_map.end()) {
        client_map.erase(it);
        return NETWORK_SUCCESS;
    }

    return NETWORK_ERROR_UNKNOWN;
}

network_result_t network_set_timeouts(network_client_handle_t client,
                                   int connect_timeout_ms,
                                   int read_timeout_ms,
                                   int write_timeout_ms) {
    if (!client) {
        return NETWORK_ERROR_UNKNOWN;
    }

    std::lock_guard<std::mutex> lock(map_mutex);
    auto it = client_map.find(client);
    if (it != client_map.end()) {
        auto timeouts = network::Timeouts{}
            .connectTimeout(std::chrono::milliseconds(connect_timeout_ms))
            .readTimeout(std::chrono::milliseconds(read_timeout_ms))
            .writeTimeout(std::chrono::milliseconds(write_timeout_ms));

        it->second->timeouts(timeouts);
        return NETWORK_SUCCESS;
    }

    return NETWORK_ERROR_UNKNOWN;
}

network_result_t network_set_proxy(network_client_handle_t client,
                                const char* host,
                                int port,
                                const char* username,
                                const char* password) {
    if (!client || !host) {
        return NETWORK_ERROR_UNKNOWN;
    }

    std::lock_guard<std::mutex> lock(map_mutex);
    auto it = client_map.find(client);
    if (it != client_map.end()) {
        network::Proxy proxy(host, port);
        if (username && password) {
            proxy.setAuth(username, password);
        }

        it->second->proxy(proxy);
        return NETWORK_SUCCESS;
    }

    return NETWORK_ERROR_UNKNOWN;
}

network_result_t network_set_ssl_verify(network_client_handle_t client,
                                     bool verify_peer,
                                     bool verify_host) {
    if (!client) {
        return NETWORK_ERROR_UNKNOWN;
    }

    std::lock_guard<std::mutex> lock(map_mutex);
    auto it = client_map.find(client);
    if (it != client_map.end()) {
        auto ssl_config = it->second->sslConfig();
        ssl_config.verifyPeer(verify_peer);
        ssl_config.verifyHost(verify_host);
        it->second->sslConfig(ssl_config);
        return NETWORK_SUCCESS;
    }

    return NETWORK_ERROR_UNKNOWN;
}

network_result_t network_perform_request(network_client_handle_t client,
                                      http_method_t method,
                                      const char* url,
                                      const char* headers_json,
                                      const char* body,
                                      int body_len,
                                      http_response_info_t* out_response) {
    if (!client || !url || !out_response) {
        return NETWORK_ERROR_UNKNOWN;
    }

    std::lock_guard<std::mutex> lock(map_mutex);
    auto it = client_map.find(client);
    if (it == client_map.end()) {
        return NETWORK_ERROR_UNKNOWN;
    }

    try {
        // Create request
        network::Request request(url);
        request.method(c_to_cpp_method(method));

        // Set headers from JSON if provided
        if (headers_json) {
            // Parse headers JSON and set them
            try {
                auto j_headers = nlohmann::json::parse(headers_json);
                for (auto& [key, value] : j_headers.items()) {
                    if (value.is_string()) {
                        request.headers().set(key, value.get<std::string>());
                    } else {
                        // Convert non-string values to string
                        request.headers().set(key, value.dump());
                    }
                }
            } catch (const nlohmann::json::parse_error& e) {
                NETWORK_LOG_WARN(network::Logger::getInstance("UnifiedNetworkInterface"),
                    "Failed to parse headers JSON: " + std::string(e.what()));
            } catch (const std::exception& e) {
                NETWORK_LOG_WARN(network::Logger::getInstance("UnifiedNetworkInterface"),
                    "Unexpected error parsing headers JSON: " + std::string(e.what()));
            } catch (...) {
                NETWORK_LOG_WARN(network::Logger::getInstance("UnifiedNetworkInterface"),
                    "Unknown error parsing headers JSON");
            }
        }

        // Set body if provided
        if (body && body_len > 0) {
            std::string body_str(body, body_len);
            request.body(body_str);
        } else if (body && body_len < 0) {
            // Body is null-terminated
            request.body(std::string(body));
        }

        // Perform request
        auto response = it->second->sendRequest(request);

        // Fill response structure
        out_response->status_code = response.statusCode();
        out_response->status_message = strdup(response.statusMessage().c_str());
        out_response->url = strdup(response.url().c_str());
        out_response->elapsed_ms = response.elapsedMilliseconds();

        // Set response body
        std::string responseBody = response.bodyString();
        out_response->body_size = responseBody.length();
        if (!responseBody.empty()) {
            out_response->body_string = strdup(responseBody.c_str());
            out_response->body_bytes = (uint8_t*)malloc(responseBody.length() * sizeof(uint8_t));
            memcpy(out_response->body_bytes, responseBody.c_str(), responseBody.length());
        } else {
            out_response->body_string = nullptr;
            out_response->body_bytes = nullptr;
            out_response->body_size = 0;
        }

        // Copy headers
        out_response->headers_count = 0;
        for (auto& [key, value] : response.headers()) {
            out_response->headers_count++;
        }

        if (out_response->headers_count > 0) {
            out_response->headers_keys = (char**)malloc(out_response->headers_count * sizeof(char*));
            out_response->headers_values = (char**)malloc(out_response->headers_count * sizeof(char*));

            int idx = 0;
            for (auto& [key, value] : response.headers()) {
                out_response->headers_keys[idx] = strdup(key.c_str());
                out_response->headers_values[idx] = strdup(value.c_str());
                idx++;
            }
        } else {
            out_response->headers_keys = nullptr;
            out_response->headers_values = nullptr;
        }

        return NETWORK_SUCCESS;
    } catch (const std::exception& e) {
        return NETWORK_ERROR_UNKNOWN;
    }
}

network_result_t network_perform_request_async(network_client_handle_t client,
                                            http_method_t method,
                                            const char* url,
                                            const char* headers_json,
                                            const char* body,
                                            int body_len,
                                            network_callback_t callback,
                                            void* user_data,
                                            network_request_handle_t* out_request) {
    if (!client || !url || !callback || !out_request) {
        return NETWORK_ERROR_UNKNOWN;
    }

    std::lock_guard<std::mutex> lock(map_mutex);
    auto it = client_map.find(client);
    if (it == client_map.end()) {
        return NETWORK_ERROR_UNKNOWN;
    }

    try {
        // Create request
        network::Request request(url);
        request.method(c_to_cpp_method(method));

        // Set headers from JSON if provided
        if (headers_json) {
            try {
                auto j_headers = nlohmann::json::parse(headers_json);
                for (auto& [key, value] : j_headers.items()) {
                    if (value.is_string()) {
                        request.headers().set(key, value.get<std::string>());
                    } else {
                        // Convert non-string values to string
                        request.headers().set(key, value.dump());
                    }
                }
            } catch (const nlohmann::json::parse_error& e) {
                NETWORK_LOG_WARN(network::Logger::getInstance("UnifiedNetworkInterface"),
                    "Failed to parse headers JSON: " + std::string(e.what()));
            } catch (const std::exception& e) {
                NETWORK_LOG_WARN(network::Logger::getInstance("UnifiedNetworkInterface"),
                    "Unexpected error parsing headers JSON: " + std::string(e.what()));
            } catch (...) {
                NETWORK_LOG_WARN(network::Logger::getInstance("UnifiedNetworkInterface"),
                    "Unknown error parsing headers JSON");
            }
        }

        // Set body if provided
        if (body && body_len > 0) {
            std::string body_str(body, body_len);
            request.body(body_str);
        } else if (body && body_len < 0) {
            // Body is null-terminated
            request.body(std::string(body));
        }

        // Create Call object
        auto call_ptr = std::make_shared<network::Call>(*it->second, request);

        // Perform async request
        call_ptr->executeAsync([callback, user_data](network::Response response) {
            http_response_info_t resp_info;
            resp_info.status_code = response.statusCode();
            resp_info.status_message = strdup(response.statusMessage().c_str());
            resp_info.url = strdup(response.url().c_str());
            resp_info.elapsed_ms = response.elapsedMilliseconds();

            // Set response body
            std::string responseBody = response.bodyString();
            resp_info.body_size = responseBody.length();
            if (!responseBody.empty()) {
                resp_info.body_string = strdup(responseBody.c_str());
                resp_info.body_bytes = (uint8_t*)malloc(responseBody.length() * sizeof(uint8_t));
                memcpy(resp_info.body_bytes, responseBody.c_str(), responseBody.length());
            } else {
                resp_info.body_string = nullptr;
                resp_info.body_bytes = nullptr;
                resp_info.body_size = 0;
            }

            // Set headers
            resp_info.headers_count = 0;
            for (auto& [key, value] : response.headers()) {
                resp_info.headers_count++;
            }

            if (resp_info.headers_count > 0) {
                resp_info.headers_keys = (char**)malloc(resp_info.headers_count * sizeof(char*));
                resp_info.headers_values = (char**)malloc(resp_info.headers_count * sizeof(char*));

                int idx = 0;
                for (auto& [key, value] : response.headers()) {
                    resp_info.headers_keys[idx] = strdup(key.c_str());
                    resp_info.headers_values[idx] = strdup(value.c_str());
                    idx++;
                }
            } else {
                resp_info.headers_keys = nullptr;
                resp_info.headers_values = nullptr;
            }

            callback(NETWORK_SUCCESS, &resp_info, user_data);

            // Clean up response info
            network_free_response(&resp_info);
        }, [callback, user_data](const std::exception& e) {
            http_response_info_t resp_info = {0};
            callback(NETWORK_ERROR_UNKNOWN, &resp_info, user_data);
        });

        // Store the call for potential cancellation
        *out_request = static_cast<network_request_handle_t>(call_ptr.get());
        request_map[*out_request] = call_ptr;

        return NETWORK_SUCCESS;
    } catch (const std::exception& e) {
        return NETWORK_ERROR_UNKNOWN;
    }
}

network_result_t network_cancel_request(network_request_handle_t request) {
    if (!request) {
        return NETWORK_ERROR_UNKNOWN;
    }

    std::lock_guard<std::mutex> lock(map_mutex);
    auto it = request_map.find(request);
    if (it != request_map.end()) {
        // Note: Currently, we can't actually cancel the request since
        // network::Call doesn't expose a way to cancel ongoing requests
        // This would require modifying the original network::Call class
        it->second->cancel();
        request_map.erase(it);
        return NETWORK_SUCCESS;
    }

    return NETWORK_ERROR_UNKNOWN;
}

void network_free_response(http_response_info_t* response) {
    if (response) {
        if (response->status_message) {
            free(response->status_message);
            response->status_message = nullptr;
        }
        if (response->url) {
            free(response->url);
            response->url = nullptr;
        }
        if (response->body_string) {
            free(response->body_string);
            response->body_string = nullptr;
        }
        if (response->body_bytes) {
            free(response->body_bytes);
            response->body_bytes = nullptr;
        }
        if (response->headers_keys) {
            for (int i = 0; i < response->headers_count; i++) {
                free(response->headers_keys[i]);
            }
            free(response->headers_keys);
            response->headers_keys = nullptr;
        }
        if (response->headers_values) {
            for (int i = 0; i < response->headers_count; i++) {
                free(response->headers_values[i]);
            }
            free(response->headers_values);
            response->headers_values = nullptr;
        }
        response->headers_count = 0;
    }
}

char* network_get_response_body_string(const http_response_info_t* response) {
    if (!response || !response->body_string) {
        return nullptr;
    }
    // 返回复制的字符串，由调用者负责释放
    return strdup(response->body_string);
}

uint8_t* network_get_response_body_bytes(const http_response_info_t* response, int* out_length) {
    if (!response || !response->body_bytes || !out_length) {
        if (out_length) {
            *out_length = 0;
        }
        return nullptr;
    }

    // 设置长度
    *out_length = response->body_size;

    // 分配新内存并复制数据，让调用者负责释放
    uint8_t* result = (uint8_t*)malloc(response->body_size * sizeof(uint8_t));
    if (result) {
        memcpy(result, response->body_bytes, response->body_size);
    }
    return result;
}

network_result_t network_set_cookie(network_client_handle_t client,
                                 const char* name,
                                 const char* value,
                                 const char* domain,
                                 const char* path) {
    if (!client || !name || !value) {
        return NETWORK_ERROR_UNKNOWN;
    }

    std::lock_guard<std::mutex> lock(map_mutex);
    auto it = client_map.find(client);
    if (it != client_map.end()) {
        it->second->addCookie(name, value);
        return NETWORK_SUCCESS;
    }

    return NETWORK_ERROR_UNKNOWN;
}

char* network_get_cookie(network_client_handle_t client,
                        const char* name) {
    if (!client || !name) {
        return nullptr;
    }

    std::lock_guard<std::mutex> lock(map_mutex);
    auto it = client_map.find(client);
    if (it != client_map.end()) {
        auto value = it->second->getCookie(name);
        return strdup(value.c_str());
    }

    return nullptr;
}

network_result_t network_clear_cookies(network_client_handle_t client) {
    if (!client) {
        return NETWORK_ERROR_UNKNOWN;
    }

    std::lock_guard<std::mutex> lock(map_mutex);
    auto it = client_map.find(client);
    if (it != client_map.end()) {
        it->second->clearCookies();
        return NETWORK_SUCCESS;
    }

    return NETWORK_ERROR_UNKNOWN;
}

network_result_t network_enable_cookie_persistence(network_client_handle_t client,
                                                const char* file_path) {
    if (!client || !file_path) {
        return NETWORK_ERROR_UNKNOWN;
    }

    std::lock_guard<std::mutex> lock(map_mutex);
    auto it = client_map.find(client);
    if (it != client_map.end()) {
        auto store = std::make_shared<network::FileCookieStore>(file_path);
        it->second->cookieStore(store);
        return NETWORK_SUCCESS;
    }

    return NETWORK_ERROR_UNKNOWN;
}

const char* network_get_version() {
    return "1.0.0";
}

network_result_t network_enable_logging(bool enabled,
                                     void (*log_callback)(int level, const char* tag, const char* message)) {
    // Note: Implementation would depend on how logging is set up
    // This is a placeholder
    return NETWORK_SUCCESS;
}