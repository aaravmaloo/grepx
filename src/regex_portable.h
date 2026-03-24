#ifndef GREPX_REGEX_PORTABLE_H
#define GREPX_REGEX_PORTABLE_H

#include <stdbool.h>
#include <stddef.h>

typedef struct {
    char *pattern;
} portable_regex_t;

int portable_regcomp(portable_regex_t *preg, const char *regex, int flags);
int portable_regexec(const portable_regex_t *preg, const char *string, size_t nmatch, void *pmatch, int flags);
void portable_regfree(portable_regex_t *preg);

#endif
