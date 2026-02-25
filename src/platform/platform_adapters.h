/**
 * @file platform_adapters.h
 * @brief Platform-specific adapters for Network Client Library
 *
 * This file provides platform-specific implementations for features
 * that vary across different operating systems.
 */

#ifndef NETWORK_PLATFORM_ADAPTERS_H
#define NETWORK_PLATFORM_ADAPTERS_H

#include "../config/network_config.h"
#include <string>
#include <memory>
#include <thread>

#ifdef NETWORK_PLATFORM_UNIX
#include <unistd.h>
#endif

#ifdef NETWORK_PLATFORM_WINDOWS
#include <windows.h>
#include <intrin.h>
#else
#include <sys/param.h>
#endif

namespace network {
namespace platform {

// Platform-specific path utilities
class PathUtils {
public:
    static std::string getAppDataPath() {
#ifdef NETWORK_PLATFORM_WINDOWS
        const char* appData = std::getenv("APPDATA");
        return appData ? std::string(appData) : ".\\";
#elif defined(NETWORK_PLATFORM_MACOS)
        const char* home = std::getenv("HOME");
        return home ? std::string(home) + "/Library/Application Support/" : "./";
#elif defined(NETWORK_PLATFORM_IOS)
        // iOS applications have limited file system access
        return "./Documents/";
#elif defined(NETWORK_PLATFORM_ANDROID)
        // Android apps typically use internal storage
        const char* dataDir = std::getenv("DATA");
        return dataDir ? std::string(dataDir) : "/data/local/tmp/";
#else
        // Unix-like systems
        const char* home = std::getenv("HOME");
        return home ? std::string(home) + "/.local/share/" : "./";
#endif
    }

    static std::string getTempPath() {
#ifdef NETWORK_PLATFORM_WINDOWS
        char buffer[MAX_PATH];
        GetTempPathA(MAX_PATH, buffer);
        return std::string(buffer);
#else
        const char* tmpdir = std::getenv("TMPDIR");
        if (tmpdir) return std::string(tmpdir);
        tmpdir = std::getenv("TEMP");
        if (tmpdir) return std::string(tmpdir);
        return "/tmp/";
#endif
    }

    static std::string getExecutablePath() {
#ifdef NETWORK_PLATFORM_WINDOWS
        char buffer[MAX_PATH];
        GetModuleFileNameA(NULL, buffer, MAX_PATH);
        return std::string(buffer);
#else
        char buffer[1024];
#ifdef NETWORK_PLATFORM_UNIX
        ssize_t len = readlink("/proc/self/exe", buffer, sizeof(buffer)-1);
        if (len != -1) {
            buffer[len] = '\0';
            return std::string(buffer);
        }
#endif
        return "./";
#endif
    }
};

// Platform-specific network utilities
class NetworkUtils {
public:
    static int getDefaultConnectionTimeout() {
#ifdef NETWORK_PLATFORM_ANDROID
        // Android has different network characteristics
        return 15000; // 15 seconds
#elif defined(NETWORK_PLATFORM_IOS)
        // iOS might have carrier network limitations
        return 10000; // 10 seconds
#elif defined(NETWORK_PLATFORM_WINDOWS)
        // Windows might have different DNS resolution times
        return 10000; // 10 seconds
#else
        // Unix-like systems typically have faster local networks
        return 7000; // 7 seconds
#endif
    }

    static int getDefaultMaxConnections() {
#ifdef NETWORK_PLATFORM_MOBILE
        // Mobile platforms should conserve resources
        return 6; // Lower connection limit for battery life
#else
        // Desktop/server platforms can handle more connections
        return 64; // Higher connection limit for performance
#endif
    }

    static bool supportsIPv6() {
#ifdef NETWORK_PLATFORM_ANDROID
        // Check Android version for IPv6 support
        // Android supports IPv6 from API level 21+
        return true; // Assume supported in modern Android
#elif defined(NETWORK_PLATFORM_IOS)
        // iOS has excellent IPv6 support
        return true;
#else
        // Most modern desktop systems support IPv6
        return true;
#endif
    }
};

// Platform-specific security utilities
class SecurityUtils {
public:
    static std::string getCertificateStorePath() {
#ifdef NETWORK_PLATFORM_WINDOWS
        // Windows uses system certificate store
        return ""; // Empty means use system store
#elif defined(NETWORK_PLATFORM_MACOS)
        // macOS uses keychain and system certificates
        return "/System/Library/Keychains/SystemRootCertificates.keychain";
#elif defined(NETWORK_PLATFORM_IOS)
        // iOS uses system-managed certificates
        return ""; // Managed by system
#elif defined(NETWORK_PLATFORM_ANDROID)
        // Android certificate store
        return "/system/etc/security/cacerts";
#else
        // Unix-like systems typically use this path
        return "/etc/ssl/certs/ca-certificates.crt";
#endif
    }

    static bool useSystemTrustStore() {
#ifdef NETWORK_PLATFORM_MOBILE
        // Mobile platforms strongly encourage system trust store usage
        return true;
#else
        return true; // Generally recommended for security
#endif
    }
};

// Platform-specific threading utilities
class ThreadingUtils {
public:
    static int getDefaultThreadCount() {
#ifdef NETWORK_PLATFORM_MOBILE
        // Conserve resources on mobile
        int cores = std::thread::hardware_concurrency();
        return cores > 2 ? cores - 1 : cores;
#else
        // Desktop/server can use more threads
        int cores = std::thread::hardware_concurrency();
        return cores > 0 ? cores : 4;
#endif
    }

    static void optimizeForPlatform(std::thread& t) {
#ifdef NETWORK_PLATFORM_ANDROID
        // On Android, set thread priority appropriately
        // This is a simplified version - in practice you'd use more sophisticated logic
#endif
    }
};

// Main adapter factory class
class PlatformAdapter {
public:
    static PathUtils& getPathUtils() {
        static PathUtils instance;
        return instance;
    }

    static NetworkUtils& getNetworkUtils() {
        static NetworkUtils instance;
        return instance;
    }

    static SecurityUtils& getSecurityUtils() {
        static SecurityUtils instance;
        return instance;
    }

    static ThreadingUtils& getThreadingUtils() {
        static ThreadingUtils instance;
        return instance;
    }

    static std::string getPlatformDescription() {
        return std::string(NETWORK_PLATFORM_NAME) + " " + NETWORK_ARCH_STRING;
    }

    static bool isMobilePlatform() {
#ifdef NETWORK_PLATFORM_MOBILE
        return true;
#elif defined(NETWORK_PLATFORM_ANDROID) || defined(NETWORK_PLATFORM_IOS)
        return true;
#else
        return false;
#endif
    }
};

} // namespace platform
} // namespace network

#endif // NETWORK_PLATFORM_ADAPTERS_H