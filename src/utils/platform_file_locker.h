#ifndef PLATFORM_FILE_LOCKER_H
#define PLATFORM_FILE_LOCKER_H

#include <string>
#ifdef _WIN32
    #include <windows.h>
#else
    #include <sys/file.h>
    #include <unistd.h>
    #include <fcntl.h>
    #include <sys/types.h>
#endif

namespace network {

/**
 * @brief Cross-platform file locker utility
 */
class PlatformFileLocker {
public:
    /**
     * @brief Acquire a file lock
     * @param filePath Path to the file to lock
     * @param writeLock Whether to acquire a write lock (exclusive) or read lock (shared)
     * @return Lock handle on success, -1 on failure
     */
    static int acquireLock(const std::string& filePath, bool writeLock = true) {
#ifdef _WIN32
        HANDLE hFile = CreateFileA(
            filePath.c_str(),
            writeLock ? GENERIC_READ | GENERIC_WRITE : GENERIC_READ,
            FILE_SHARE_READ,  // Don't allow other writers when write lock is requested
            NULL,
            OPEN_ALWAYS,
            FILE_ATTRIBUTE_NORMAL,
            NULL
        );

        if (hFile == INVALID_HANDLE_VALUE) {
            return -1;
        }

        DWORD dwFlags = writeLock ? LOCKFILE_EXCLUSIVE_LOCK : 0;
        dwFlags |= LOCKFILE_FAIL_IMMEDIATELY;

        OVERLAPPED overlapped = {0};
        if (LockFileEx(hFile, dwFlags, 0, 1, 0, &overlapped)) {
            return reinterpret_cast<intptr_t>(hFile);
        } else {
            CloseHandle(hFile);
            return -1;
        }
#else
        int fd = open(filePath.c_str(), writeLock ? O_RDWR | O_CREAT : O_RDONLY, 0644);
        if (fd < 0) {
            return -1;
        }

        int lockType = writeLock ? LOCK_EX : LOCK_SH;
        if (flock(fd, lockType | LOCK_NB) == 0) {
            return fd;
        } else {
            close(fd);
            return -1;
        }
#endif
    }

    /**
     * @brief Release a file lock
     * @param lockHandle The handle returned by acquireLock
     */
    static void releaseLock(int lockHandle) {
        if (lockHandle < 0) return;

#ifdef _WIN32
        HANDLE hFile = reinterpret_cast<HANDLE>(static_cast<intptr_t>(lockHandle));
        OVERLAPPED overlapped = {0};
        UnlockFileEx(hFile, 0, 1, 0, &overlapped);
        CloseHandle(hFile);
#else
        flock(lockHandle, LOCK_UN);
        close(lockHandle);
#endif
    }
};

} // namespace network

#endif // PLATFORM_FILE_LOCKER_H