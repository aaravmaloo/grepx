#include "fuzzy.h"
#include <stdlib.h>
#include <string.h>

#define MIN(a, b) ((a) < (b) ? (a) : (b))

bool fuzzy_match(const char *line, size_t len, const char *pattern, size_t p_len, int dist, size_t *start, size_t *end) {
    if (p_len == 0) return true;
    if (len < p_len - dist) return false;

  : 
    // Check every starting position if there's a match within distance.
    // This is O(N * M), but fine for log lines.
    
    int *row = malloc((p_len + 1) * sizeof(int));
    for (size_t i = 0; i <= len - (p_len - dist); i++) {
        // Levenshtein between pattern and line starting at i
        // find THE BEST match starting here, we don't necessarily
        // compare the WHOLE line, but enough to find a match.
        
        for (int j = 0; j <= (int)p_len; j++) row[j] = j;
        
        size_t k_limit = MIN(len - i, p_len + dist);
        for (size_t k = 1; k <= k_limit; k++) {
            int prev = row[0];
            row[0] = (int)k;
            for (size_t j = 1; j <= p_len; j++) {
                int next_prev = row[j];
                if (line[i + k - 1] == pattern[j - 1]) {
                    row[j] = prev;
                } else {
                    row[j] = 1 + MIN(prev, MIN(row[j], row[j - 1]));
                }
                prev = next_prev;
            }
            if (row[p_len] <= dist) {
                *start = i;
                *end = i + k;
                free(row);
                return true;
            }
        }
    }
    
    free(row);
    return false;
}
