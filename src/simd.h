#ifndef GREPX_SIMD_H
#define GREPX_SIMD_H

#include <stddef.h>
#include <stdbool.h>

// Check if string contains any regex metacharacters
bool is_literal(const char *pattern);

// Search for literal pattern in data using SIMD if available
const char *simd_strstr(const char *haystack, size_t haystack_len, const char *needle, size_t needle_len);

#endif // GREPX_SIMD_H
