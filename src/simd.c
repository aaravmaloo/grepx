#include "simd.h"
#include <string.h>

#ifdef __x86_64__
#include <immintrin.h>
#include <nmmintrin.h>
#endif

bool is_literal(const char *pattern) {
    const char *meta = ".[{()*+?|^$\\";
    while (*pattern) {
        if (strchr(meta, *pattern)) return false;
        pattern++;
    }
    return true;
}

#ifdef __x86_64__
static const char *sse42_strstr(const char *haystack, size_t hlen, const char *needle, size_t nlen) {
    if (nlen > 16) return NULL; // SSE4.2 cmpestri works up to 16 bytes
    
    for (size_t i = 0; i <= hlen - nlen; ) {
        __m128i n = _mm_loadu_si128((const __m128i *)needle);
        __m128i h = _mm_loadu_si128((const __m128i *)(haystack + i));
        
        int res = _mm_cmpestri(n, (int)nlen, h, (int)(hlen - i),
                              _SIDD_UBYTE_OPS | _SIDD_CMP_EQUAL_ORDERED | _SIDD_BIT_MASK);
        
        if (res < 16) {
            if (res + i <= hlen - nlen) return haystack + i + res;
            return NULL;
        }
        i += 16;
    }
    return NULL;
}
#endif

// Boyer-Moore-Horspool for longer strings or fallback
static const char *bmh_strstr(const char *haystack, size_t hlen, const char *needle, size_t nlen) {
    if (nlen == 0) return haystack;
    if (nlen > hlen) return NULL;

    size_t skip[256];
    for (int i = 0; i < 256; i++) skip[i] = nlen;
    for (size_t i = 0; i < nlen - 1; i++) skip[(unsigned char)needle[i]] = nlen - 1 - i;

    for (size_t i = 0; i <= hlen - nlen; ) {
        size_t j = nlen - 1;
        while (haystack[i + j] == needle[j]) {
            if (j == 0) return haystack + i;
            j--;
        }
        i += skip[(unsigned char)haystack[i + nlen - 1]];
    }
    return NULL;
}

const char *simd_strstr(const char *haystack, size_t hlen, const char *needle, size_t nlen) {
#ifdef __x86_64__
    if (nlen > 0 && nlen <= 16) {
        const char *found = sse42_strstr(haystack, hlen, needle, nlen);
        if (found) return found;
    }
#endif
    return bmh_strstr(haystack, hlen, needle, nlen);
}
