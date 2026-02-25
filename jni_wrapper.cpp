/*
 * JNI wrapper for Android Java interface to the unified network library
 * This allows Android apps to use the C++ network library via Java/Kotlin
 */

#include <jni.h>
#include <string>
#include <memory>
#include "unified_network_interface.h"

extern "C" {

// Java class names
static const char* JAVA_RESPONSE_CLASS = "com/network/HttpResponse";
static const char* JAVA_CLIENT_CLASS = "com/network/NetworkClient";

// Global JVM reference for callbacks
static JavaVM* g_jvm = nullptr;

JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM* vm, void* reserved) {
    g_jvm = vm;
    return JNI_VERSION_1_6;
}

// Initialize the network library
JNIEXPORT jint JNICALL
Java_com_network_NetworkClient_nativeInit(JNIEnv* env, jclass clazz) {
    return static_cast<jint>(network_init());
}

// Cleanup the network library
JNIEXPORT jint JNICALL
Java_com_network_NetworkClient_nativeCleanup(JNIEnv* env, jclass clazz) {
    return static_cast<jint>(network_cleanup());
}

// Create a new client instance
JNIEXPORT jlong JNICALL
Java_com_network_NetworkClient_nativeCreateClient(JNIEnv* env, jclass clazz) {
    network_client_handle_t handle = network_create_client();
    return reinterpret_cast<jlong>(handle);
}

// Destroy a client instance
JNIEXPORT jint JNICALL
Java_com_network_NetworkClient_nativeDestroyClient(JNIEnv* env, jclass clazz, jlong clientHandle) {
    network_client_handle_t client = reinterpret_cast<network_client_handle_t>(clientHandle);
    return static_cast<jint>(network_destroy_client(client));
}

// Perform a synchronous request
JNIEXPORT jobject JNICALL
Java_com_network_NetworkClient_nativePerformRequest(JNIEnv* env, jclass clazz,
                                                   jlong clientHandle,
                                                   jint method,
                                                   jstring jurl,
                                                   jstring jheadersJson,
                                                   jbyteArray jbody) {
    network_client_handle_t client = reinterpret_cast<network_client_handle_t>(clientHandle);

    const char* url = env->GetStringUTFChars(jurl, nullptr);
    const char* headersJson = jheadersJson ? env->GetStringUTFChars(jheadersJson, nullptr) : nullptr;

    jbyte* body = nullptr;
    jsize bodyLen = 0;
    if (jbody) {
        body = env->GetByteArrayElements(jbody, nullptr);
        bodyLen = env->GetArrayLength(jbody);
    }

    http_response_info_t response_info;
    network_result_t result = network_perform_request(
        client,
        static_cast<http_method_t>(method),
        url,
        headersJson,
        reinterpret_cast<const char*>(body),
        bodyLen,
        &response_info
    );

    // Convert response to Java object
    jclass responseClass = env->FindClass(JAVA_RESPONSE_CLASS);
    jmethodID constructor = env->GetMethodID(responseClass, "<init>", "(IILjava/lang/String;)V");

    jstring jStatusMessage = env->NewStringUTF(response_info.status_message ? response_info.status_message : "");
    jobject responseObj = env->NewObject(responseClass, constructor,
                                        static_cast<jint>(result),
                                        response_info.status_code,
                                        jStatusMessage);

    // Clean up
    if (jurl) env->ReleaseStringUTFChars(jurl, url);
    if (jheadersJson) env->ReleaseStringUTFChars(jheadersJson, headersJson);
    if (jbody) env->ReleaseByteArrayElements(jbody, body, JNI_ABORT);
    network_free_response(&response_info);

    return responseObj;
}

// Set timeout configuration
JNIEXPORT jint JNICALL
Java_com_network_NetworkClient_nativeSetTimeouts(JNIEnv* env, jclass clazz,
                                                 jlong clientHandle,
                                                 jint connectTimeoutMs,
                                                 jint readTimeoutMs,
                                                 jint writeTimeoutMs) {
    network_client_handle_t client = reinterpret_cast<network_client_handle_t>(clientHandle);
    return static_cast<jint>(network_set_timeouts(client, connectTimeoutMs, readTimeoutMs, writeTimeoutMs));
}

// Set proxy configuration
JNIEXPORT jint JNICALL
Java_com_network_NetworkClient_nativeSetProxy(JNIEnv* env, jclass clazz,
                                              jlong clientHandle,
                                              jstring jhost,
                                              jint port,
                                              jstring jusername,
                                              jstring jpassword) {
    network_client_handle_t client = reinterpret_cast<network_client_handle_t>(clientHandle);

    const char* host = env->GetStringUTFChars(jhost, nullptr);
    const char* username = jusername ? env->GetStringUTFChars(jusername, nullptr) : nullptr;
    const char* password = jpassword ? env->GetStringUTFChars(jpassword, nullptr) : nullptr;

    network_result_t result = network_set_proxy(client, host, port, username, password);

    if (jhost) env->ReleaseStringUTFChars(jhost, host);
    if (jusername) env->ReleaseStringUTFChars(jusername, username);
    if (jpassword) env->ReleaseStringUTFChars(jpassword, password);

    return static_cast<jint>(result);
}

// Enable cookie persistence
JNIEXPORT jint JNICALL
Java_com_network_NetworkClient_nativeEnableCookiePersistence(JNIEnv* env, jclass clazz,
                                                            jlong clientHandle,
                                                            jstring jfilePath) {
    network_client_handle_t client = reinterpret_cast<network_client_handle_t>(clientHandle);
    const char* filePath = env->GetStringUTFChars(jfilePath, nullptr);

    network_result_t result = network_enable_cookie_persistence(client, filePath);

    if (jfilePath) env->ReleaseStringUTFChars(jfilePath, filePath);

    return static_cast<jint>(result);
}

// Get library version
JNIEXPORT jstring JNICALL
Java_com_network_NetworkClient_nativeGetVersion(JNIEnv* env, jclass clazz) {
    const char* version = network_get_version();
    return env->NewStringUTF(version);
}

// Async callback helper function to call Java methods
void asyncCallbackHelper(network_result_t result, const http_response_info_t* response, void* userData) {
    // This function would bridge the C++ async callback to Java
    // Implementation details would depend on the specific callback mechanism
    JNIEnv* env;
    bool detach = false;

    int status = g_jvm->GetEnv((void**)&env, JNI_VERSION_1_6);
    if (status == JNI_EDETACHED) {
        if (g_jvm->AttachCurrentThread(&env, nullptr) != 0) {
            return;
        }
        detach = true;
    }

    // Process callback data and call Java methods
    // This is a simplified placeholder
    if (userData) {
        // In a real implementation, this would contain references to the Java callback object
    }

    if (detach) {
        g_jvm->DetachCurrentThread();
    }
}

// Perform an asynchronous request
JNIEXPORT jint JNICALL
Java_com_network_NetworkClient_nativePerformRequestAsync(JNIEnv* env, jclass clazz,
                                                         jlong clientHandle,
                                                         jint method,
                                                         jstring jurl,
                                                         jstring jheadersJson,
                                                         jbyteArray jbody,
                                                         jobject callback) {
    network_client_handle_t client = reinterpret_cast<network_client_handle_t>(clientHandle);

    const char* url = env->GetStringUTFChars(jurl, nullptr);
    const char* headersJson = jheadersJson ? env->GetStringUTFChars(jheadersJson, nullptr) : nullptr;

    jbyte* body = nullptr;
    jsize bodyLen = 0;
    if (jbody) {
        body = env->GetByteArrayElements(jbody, nullptr);
        bodyLen = env->GetArrayLength(jbody);
    }

    network_request_handle_t requestHandle;
    jobject globalCallback = env->NewGlobalRef(callback);

    network_result_t result = network_perform_request_async(
        client,
        static_cast<http_method_t>(method),
        url,
        headersJson,
        reinterpret_cast<const char*>(body),
        bodyLen,
        asyncCallbackHelper,
        globalCallback,
        &requestHandle
    );

    // Clean up
    if (jurl) env->ReleaseStringUTFChars(jurl, url);
    if (jheadersJson) env->ReleaseStringUTFChars(jheadersJson, headersJson);
    if (jbody) env->ReleaseByteArrayElements(jbody, body, JNI_ABORT);

    return static_cast<jint>(result);
}

}