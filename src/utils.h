#ifndef GREPX_UTILS_H
#define GREPX_UTILS_H

#include <stddef.h>
#include <stdbool.h>
#include <time.h>

// Use our own timing function to avoid CLOCK_MONOTONIC conflicts
int grepx_gettime(struct timespec *spec);

typedef struct {
    void *ptr;
    size_t size;
} mapped_file_t;

// Map file into memory (portable-ish wrapper)
mapped_file_t map_file(const char *path);
void unmap_file(mapped_file_t mf);

// Heuristic to detect binary files (checks for NUL bytes in first 8KB)
bool is_binary(const void *buf, size_t size);

// UTF-8 utilities
bool is_utf8(const void *buf, size_t size);
size_t utf8_strlen(const char *s, size_t len);

#endif // GREPX_UTILS_H
