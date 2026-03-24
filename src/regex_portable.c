#include "regex_portable.h"
#include <stdlib.h>
#include <string.h>

int portable_regcomp(portable_regex_t *preg, const char *regex, int flags) {
    (void)flags;
    preg->pattern = strdup(regex);
    return 0;
}

static bool match_here(const char *re, const char *text);

static bool match_star(int c, const char *re, const char *text) {
    do {
        if (match_here(re, text)) return true;
    } while (*text != '\0' && (*text++ == c || c == '.'));
    return false;
}

static bool match_here(const char *re, const char *text) {
    if (re[0] == '\0') return true;
    if (re[1] == '*') return match_star(re[0], re + 2, text);
    if (re[0] == '$' && re[1] == '\0') return *text == '\0';
    if (*text != '\0' && (re[0] == '.' || re[0] == *text)) return match_here(re + 1, text + 1);
    return false;
}

int portable_regexec(const portable_regex_t *preg, const char *text, size_t nmatch, void *pmatch, int flags) {
    (void)nmatch; (void)pmatch; (void)flags;
    const char *re = preg->pattern;
    if (re[0] == '^') return match_here(re + 1, text) ? 0 : 1;
    do {
        if (match_here(re, text)) return 0;
    } while (*text++ != '\0');
    return 1;
}

void portable_regfree(portable_regex_t *preg) {
    free(preg->pattern);
}
