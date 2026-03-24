#include "regex.h"
#include <string.h>
#include <stdlib.h>

int regex_compile(regex_ctx_t *ctx, const char *pattern, bool ignore_case) {
    ctx->ignore_case = ignore_case;
#if USE_POSIX_REGEX
    int flags = REG_EXTENDED;
    if (ignore_case) flags |= REG_ICASE;
    return regcomp(&ctx->preg, pattern, flags);
#else
    return portable_regcomp(&ctx->preg, pattern, ignore_case ? 1 : 0);
#endif
}

bool regex_match(const regex_ctx_t *ctx, const char *line, size_t len, size_t *start, size_t *end) {
    char *tmp = malloc(len + 1);
    memcpy(tmp, line, len);
    tmp[len] = '\0';
    
    bool matched = false;
#if USE_POSIX_REGEX
    regmatch_t pmatch[1];
    int ret = regexec(&ctx->preg, tmp, 1, pmatch, 0);
    matched = (ret == 0);
    if (matched) {
        *start = pmatch[0].rm_so;
        *end = pmatch[0].rm_eo;
    }
#else
    int ret = portable_regexec(&ctx->preg, tmp, 0, NULL, 0);
    matched = (ret == 0);
    if (matched) {
        *start = 0; // Portable doesn't return positions easily
        *end = len;
    }
#endif
    
    free(tmp);
    return matched;
}

void regex_free(regex_ctx_t *ctx) {
#if USE_POSIX_REGEX
    regfree(&ctx->preg);
#else
    portable_regfree(&ctx->preg);
#endif
}
