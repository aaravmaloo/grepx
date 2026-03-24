#ifndef GREPX_REGEX_H
#define GREPX_REGEX_H

#include <stddef.h>
#include <stdbool.h>

#ifdef _WIN32
#include "regex_portable.h"
#define USE_POSIX_REGEX 0
#else
#include <regex.h>
#define USE_POSIX_REGEX 1
#endif

typedef struct {
#if USE_POSIX_REGEX
    regex_t preg;
#else
    portable_regex_t preg;
#endif
    bool ignore_case;
    bool invert;
    bool word_match;
    bool line_match;
} regex_ctx_t;

int regex_compile(regex_ctx_t *ctx, const char *pattern, bool ignore_case);
bool regex_match(const regex_ctx_t *ctx, const char *line, size_t len, size_t *start, size_t *end);
void regex_free(regex_ctx_t *ctx);

#endif // GREPX_REGEX_H
