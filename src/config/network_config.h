/**
 * @file network_config.h
 * @brief Cross-platform configuration header for Network Client Library
 *
 * This file defines platform-specific macros and configurations needed for
 * cross-platform compatibility.
 */

#ifndef NETWORK_CONFIG_H
#define NETWORK_CONFIG_H

// Platform detection macros
#if defined(_WIN32) || defined(_WIN64)
    #define NETWORK_PLATFORM_WINDOWS 1
    #define NETWORK_PLATFORM_NAME "Windows"
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #include <windows.h>
#elif defined(__APPLE__)
    #include <TargetConditionals.h>
    #if TARGET_IPHONE_SIMULATOR
        #define NETWORK_PLATFORM_IOS 1
        #define NETWORK_PLATFORM_NAME "iOS_Simulator"
    #elif TARGET_OS_IPHONE
        #define NETWORK_PLATFORM_IOS 1
        #define NETWORK_PLATFORM_NAME "iOS"
    #elif TARGET_OS_MAC
        #define NETWORK_PLATFORM_MACOS 1
        #define NETWORK_PLATFORM_NAME "macOS"
    #else
        #error "Unknown Apple platform"
    #endif
#elif defined(__ANDROID__)
    #define NETWORK_PLATFORM_ANDROID 1
    #define NETWORK_PLATFORM_NAME "Android"
    #include <android/log.h>
#elif defined(__linux__)
    #define NETWORK_PLATFORM_LINUX 1
    #define NETWORK_PLATFORM_NAME "Linux"
#elif defined(__EMSCRIPTEN__)
    #define NETWORK_PLATFORM_WEB 1
    #define NETWORK_PLATFORM_NAME "Web"
#else
    #define NETWORK_PLATFORM_UNIX 1
    #define NETWORK_PLATFORM_NAME "Unix"
#endif

// Visibility control for shared libraries
#if defined(_WIN32)
    #ifdef NETWORK_DLL_EXPORTS
        #define NETWORK_API __declspec(dllexport)
    #elif defined(NETWORK_DLL_IMPORTS)
        #define NETWORK_API __declspec(dllimport)
    #else
        #define NETWORK_API
    #endif
#else
    #define NETWORK_API __attribute__((visibility("default")))
#endif

// Deprecated attribute
#if defined(__GNUC__) || defined(__clang__)
    #define NETWORK_DEPRECATED __attribute__((deprecated))
#elif defined(_MSC_VER)
    #define NETWORK_DEPRECATED __declspec(deprecated)
#else
    #define NETWORK_DEPRECATED
#endif

// Likely/unlikely hints for optimization
#if defined(__GNUC__) || defined(__clang__)
    #define NETWORK_LIKELY(x) __builtin_expect(!!(x), 1)
    #define NETWORK_UNLIKELY(x) __builtin_expect(!!(x), 0)
#else
    #define NETWORK_LIKELY(x) (x)
    #define NETWORK_UNLIKELY(x) (x)
#endif

// Thread-local storage
#if defined(_MSC_VER) && (_MSC_VER < 1900)
    #define NETWORK_THREAD_LOCAL __declspec(thread)
#elif defined(__GNUC__) || defined(__clang__)
    #define NETWORK_THREAD_LOCAL __thread
#else
    #define NETWORK_THREAD_LOCAL thread_local
#endif

// Compiler version detection
#ifdef _MSC_VER
    #define NETWORK_COMPILER_MSVC _MSC_VER
    #define NETWORK_COMPILER_STRING "MSVC " #_MSC_VER
#elif defined(__clang__)
    #define NETWORK_COMPILER_CLANG (__clang_major__ * 100 + __clang_minor__)
    #define NETWORK_COMPILER_STRING "Clang " #__clang_major__ "." #__clang_minor__
#elif defined(__GNUC__)
    #define NETWORK_COMPILER_GCC (__GNUC__ * 100 + __GNUC_MINOR__)
    #define NETWORK_COMPILER_STRING "GCC " #__GNUC__ "." #__GNUC_MINOR__
#else
    #define NETWORK_COMPILER_STRING "Unknown"
#endif

// C++ Standard version
#define NETWORK_CPP_VERSION __cplusplus

// Endianness detection
#if defined(__BYTE_ORDER__) && defined(__ORDER_LITTLE_ENDIAN__)
    #if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
        #define NETWORK_LITTLE_ENDIAN 1
        #undef NETWORK_BIG_ENDIAN
    #else
        #undef NETWORK_LITTLE_ENDIAN
        #define NETWORK_BIG_ENDIAN 1
    #endif
#elif defined(__LITTLE_ENDIAN__) || (defined(_WIN32) && !defined(__APPLE__)) || \
      (defined(__BYTE_ORDER) && defined(__LITTLE_ENDIAN) && __BYTE_ORDER == __LITTLE_ENDIAN)
    #define NETWORK_LITTLE_ENDIAN 1
    #undef NETWORK_BIG_ENDIAN
#else
    #undef NETWORK_LITTLE_ENDIAN
    #define NETWORK_BIG_ENDIAN 1
#endif

// Architecture detection
#if defined(__x86_64__) || defined(_M_X64)
    #define NETWORK_ARCH_X64 1
    #define NETWORK_ARCH_STRING "x86_64"
#elif defined(__i386__) || defined(_M_IX86)
    #define NETWORK_ARCH_X86 1
    #define NETWORK_ARCH_STRING "x86"
#elif defined(__aarch64__) || defined(_M_ARM64)
    #define NETWORK_ARCH_ARM64 1
    #define NETWORK_ARCH_STRING "ARM64"
#elif defined(__arm__) || defined(_M_ARM)
    #define NETWORK_ARCH_ARM 1
    #define NETWORK_ARCH_STRING "ARM"
#elif defined(__riscv)
    #define NETWORK_ARCH_RISCV 1
    #define NETWORK_ARCH_STRING "RISC-V"
#else
    #define NETWORK_ARCH_STRING "Unknown"
#endif

// Alignment attributes
#if defined(__GNUC__) || defined(__clang__)
    #define NETWORK_ALIGN(alignment) __attribute__((aligned(alignment)))
#elif defined(_MSC_VER)
    #define NETWORK_ALIGN(alignment) __declspec(align(alignment))
#else
    #define NETWORK_ALIGN(alignment)
#endif

// Warning suppression
#ifdef _MSC_VER
    #define NETWORK_PUSH_WARNINGS __pragma(warning(push))
    #define NETWORK_POP_WARNINGS __pragma(warning(pop))
    #define NETWORK_DISABLE_WARNING(warningNumber) __pragma(warning(disable:warningNumber))
#else
    #define NETWORK_PUSH_WARNINGS _Pragma("GCC diagnostic push")
    #define NETWORK_POP_WARNINGS _Pragma("GCC diagnostic pop")
    #define NETWORK_DISABLE_WARNING(warningName) _Pragma(#warningName)
#endif

// API visibility control
#ifndef NETWORK_API
    #ifdef NETWORK_STATIC_DEFINE
        #define NETWORK_API
    #else
        #ifdef _WIN32
            #ifdef NETWORK_SHARED_DEFINE
                #define NETWORK_API __declspec(dllexport)
            #else
                #define NETWORK_API __declspec(dllimport)
            #endif
        #else
            #define NETWORK_API __attribute__((visibility("default")))
        #endif
    #endif
#endif

// Null pointer constant
#ifndef NETWORK_NULLPTR
    #if NETWORK_CPP_VERSION >= 201103L
        #define NETWORK_NULLPTR nullptr
    #else
        #define NETWORK_NULLPTR NULL
    #endif
#endif

// String literal macros
#ifndef NETWORK_TEXT
    #if defined(_UNICODE) || defined(UNICODE)
        #include <wchar.h>
        #define NETWORK_TEXT(x) L##x
        #define NETWORK_STRLEN wcslen
        #define NETWORK_STRCMP wcscmp
    #else
        #define NETWORK_TEXT(x) x
        #define NETWORK_STRLEN strlen
        #define NETWORK_STRCMP strcmp
    #endif
#endif

// Export macro for public API
#ifndef NETWORK_EXPORT
    #ifdef NETWORK_STATIC_DEFINE
        #define NETWORK_EXPORT
    #else
        #ifdef _WIN32
            #ifdef NETWORK_LIBRARY
                #define NETWORK_EXPORT __declspec(dllexport)
            #else
                #define NETWORK_EXPORT __declspec(dllimport)
            #endif
        #else
            #define NETWORK_EXPORT __attribute__((visibility("default")))
        #endif
    #endif
#endif

#endif // NETWORK_CONFIG_H