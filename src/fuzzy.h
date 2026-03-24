#ifndef GREPX_FUZZY_H
#define GREPX_FUZZY_H

#include <stddef.h>
#include <stdbool.h>

// Search for pattern in line within distance 'dist'
// Returns true if found, sets *start and *end to matching range
bool fuzzy_match(const char *line, size_t len, const char *pattern, size_t p_len, int dist, size_t *start, size_t *end);

#endif // GREPX_FUZZY_H
