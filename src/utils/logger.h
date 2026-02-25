/**
 * @file logger.h
 * @brief Advanced logging system for Network Client Library
 *
 * This file provides a comprehensive logging system with multiple log levels,
 * platform-specific log sinks, and configurable log formatting.
 */

#ifndef NETWORK_LOGGER_H
#define NETWORK_LOGGER_H

#include <string>
#include <memory>
#include <functional>
#include <iostream>
#include <fstream>
#include <sstream>
#include <chrono>
#include <iomanip>
#include <mutex>
#include <thread>
#include <unordered_map>

#include "../config/network_config.h"

#ifdef NETWORK_PLATFORM_ANDROID
#include <android/log.h>
#endif

namespace network {

enum class LogLevel {
    DEBUG = 0,
    INFO = 1,
    WARN = 2,
    ERROR = 3,
    FATAL = 4
};

class Logger {
public:
    using LogFunction = std::function<void(LogLevel level, const std::string& tag, const std::string& message)>;

    explicit Logger(const std::string& tag = "NetworkClient")
        : tag_(tag), minLevel_(LogLevel::INFO), enabled_(true) {
#ifdef NETWORK_PLATFORM_ANDROID
        logFunc_ = [this](LogLevel level, const std::string& tag, const std::string& message) {
            int androidLevel;
            switch(level) {
                case LogLevel::DEBUG: androidLevel = ANDROID_LOG_DEBUG; break;
                case LogLevel::INFO: androidLevel = ANDROID_LOG_INFO; break;
                case LogLevel::WARN: androidLevel = ANDROID_LOG_WARN; break;
                case LogLevel::ERROR: androidLevel = ANDROID_LOG_ERROR; break;
                case LogLevel::FATAL: androidLevel = ANDROID_LOG_FATAL; break;
                default: androidLevel = ANDROID_LOG_DEFAULT;
            }
            __android_log_print(androidLevel, tag.c_str(), "%s", message.c_str());
        };
#else
        logFunc_ = [this](LogLevel level, const std::string& tag, const std::string& message) {
            std::lock_guard<std::mutex> lock(mutex_);

            auto now = std::chrono::system_clock::now();
            auto time_t = std::chrono::system_clock::to_time_t(now);
            auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                now.time_since_epoch()) % 1000;

            std::stringstream ss;
            ss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
            ss << '.' << std::setfill('0') << std::setw(3) << ms.count();

            std::string levelStr;
            switch(level) {
                case LogLevel::DEBUG: levelStr = "DEBUG"; break;
                case LogLevel::INFO: levelStr = "INFO"; break;
                case LogLevel::WARN: levelStr = "WARN"; break;
                case LogLevel::ERROR: levelStr = "ERROR"; break;
                case LogLevel::FATAL: levelStr = "FATAL"; break;
            }

            std::cout << "[" << ss.str() << "] [" << levelStr << "] ["
                      << tag << "] [T:" << std::this_thread::get_id() << "] "
                      << message << std::endl;
        };
#endif
    }

    static std::shared_ptr<Logger> getInstance(const std::string& tag = "NetworkClient") {
        static std::mutex mutex;
        static std::unordered_map<std::string, std::weak_ptr<Logger>> instances;

        std::lock_guard<std::mutex> lock(mutex);
        auto it = instances.find(tag);
        std::shared_ptr<Logger> logger;

        if (it != instances.end()) {
            logger = it->second.lock();
        }

        if (!logger) {
            logger = std::shared_ptr<Logger>(new Logger(tag));
            instances[tag] = logger;
        }

        return logger;
    }

    void setLogLevel(LogLevel level) {
        minLevel_ = level;
    }

    LogLevel getLogLevel() const {
        return minLevel_;
    }

    void setLogFunction(LogFunction func) {
        logFunc_ = func;
    }

    void setEnabled(bool enabled) {
        enabled_ = enabled;
    }

    void log(LogLevel level, const std::string& message) {
        if (!enabled_ || level < minLevel_) {
            return;
        }
        logFunc_(level, tag_, message);
    }

    void debug(const std::string& message) {
        log(LogLevel::DEBUG, message);
    }

    void info(const std::string& message) {
        log(LogLevel::INFO, message);
    }

    void warn(const std::string& message) {
        log(LogLevel::WARN, message);
    }

    void error(const std::string& message) {
        log(LogLevel::ERROR, message);
    }

    void fatal(const std::string& message) {
        log(LogLevel::FATAL, message);
    }

private:
    std::string tag_;
    LogLevel minLevel_;
    bool enabled_;
    LogFunction logFunc_;
    std::mutex mutex_;
};

// Convenience macros for logging
#define NETWORK_LOG_DEBUG(logger, message) \
    do { \
        if (logger) { \
            std::ostringstream oss; \
            oss << message; \
            logger->debug(oss.str()); \
        } \
    } while(0)

#define NETWORK_LOG_INFO(logger, message) \
    do { \
        if (logger) { \
            std::ostringstream oss; \
            oss << message; \
            logger->info(oss.str()); \
        } \
    } while(0)

#define NETWORK_LOG_WARN(logger, message) \
    do { \
        if (logger) { \
            std::ostringstream oss; \
            oss << message; \
            logger->warn(oss.str()); \
        } \
    } while(0)

#define NETWORK_LOG_ERROR(logger, message) \
    do { \
        if (logger) { \
            std::ostringstream oss; \
            oss << message; \
            logger->error(oss.str()); \
        } \
    } while(0)

#define NETWORK_LOG_FATAL(logger, message) \
    do { \
        if (logger) { \
            std::ostringstream oss; \
            oss << message; \
            logger->fatal(oss.str()); \
        } \
    } while(0)

} // namespace network

#endif // NETWORK_LOGGER_H