#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/mman.h>
#include <unistd.h>
#endif

mapped_file_t map_file(const char *path) {
    mapped_file_t mf = {NULL, 0};

#ifdef _WIN32
    HANDLE hFile = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE) return mf;

    LARGE_INTEGER size;
    if (!GetFileSizeEx(hFile, &size)) {
        CloseHandle(hFile);
        return mf;
    }
    mf.size = (size_t)size.QuadPart;

    if (mf.size == 0) {
        CloseHandle(hFile);
        return mf;
    }

    HANDLE hMap = CreateFileMapping(hFile, NULL, PAGE_READONLY, 0, 0, NULL);
    if (hMap == NULL) {
        CloseHandle(hFile);
        return mf;
    }

    mf.ptr = MapViewOfFile(hMap, FILE_MAP_READ, 0, 0, 0);
    CloseHandle(hMap);
    CloseHandle(hFile);
#else
    int fd = open(path, O_RDONLY);
    if (fd < 0) return mf;

    struct stat st;
    if (fstat(fd, &st) < 0) {
        close(fd);
        return mf;
    }
    mf.size = st.st_size;

    if (mf.size == 0) {
        close(fd);
        return mf;
    }

    mf.ptr = mmap(NULL, mf.size, PROT_READ, MAP_PRIVATE, fd, 0);
    close(fd);

    if (mf.ptr == MAP_FAILED) {
        mf.ptr = NULL;
        mf.size = 0;
    }
#endif

    return mf;
}

void unmap_file(mapped_file_t mf) {
    if (mf.ptr == NULL) return;
#ifdef _WIN32
    UnmapViewOfFile(mf.ptr);
#else
    munmap(mf.ptr, mf.size);
#endif
}

bool is_binary(const void *buf, size_t size) {
    const char *data = buf;
    size_t check_len = (size > 8192) ? 8192 : size;
    for (size_t i = 0; i < check_len; i++) {
        if (data[i] == '\0') return true;
    }
    return false;
}

bool is_utf8(const void *buf, size_t size) {
    const unsigned char *data = buf;
    for (size_t i = 0; i < size; i++) {
        if (data[i] < 0x80) continue;
        if ((data[i] & 0xE0) == 0xC0) {
            if (i + 1 >= size || (data[i+1] & 0xC0) != 0x80) return false;
            i++;
        } else if ((data[i] & 0xF0) == 0xE0) {
            if (i + 2 >= size || (data[i+1] & 0xC0) != 0x80 || (data[i+2] & 0xC0) != 0x80) return false;
            i += 2;
        } else if ((data[i] & 0xF8) == 0xF0) {
            if (i + 3 >= size || (data[i+1] & 0xC0) != 0x80 || (data[i+2] & 0xC0) != 0x80 || (data[i+3] & 0xC0) != 0x80) return false;
            i += 3;
        } else {
            return false;
        }
    }
    return true;
}

#ifdef _WIN32
int grepx_gettime(struct timespec *spec) {
    static double period = 0;
    if (period == 0) {
        LARGE_INTEGER freq;
        QueryPerformanceFrequency(&freq);
        period = 1.0 / freq.QuadPart;
    }
    LARGE_INTEGER count;
    QueryPerformanceCounter(&count);
    double sec = count.QuadPart * period;
    spec->tv_sec = (time_t)sec;
    spec->tv_nsec = (long)((sec - spec->tv_sec) * 1e9);
    return 0;
}
#else
int grepx_gettime(struct timespec *spec) {
    return clock_gettime(CLOCK_MONOTONIC, spec);
}
#endif

size_t utf8_strlen(const char *s, size_t len) {
    size_t count = 0;
    for (size_t i = 0; i < len; i++) {
        if (((unsigned char)s[i] & 0xC0) != 0x80) count++;
    }
    return count;
}
