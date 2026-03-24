#ifndef GREPX_SEARCH_H
#define GREPX_SEARCH_H

#include "regex.h"
#include "output.h"
#include "stats.h"
#include <stddef.h>

typedef struct {
    const char *pattern;
    size_t pattern_len;
    regex_ctx_t *regex_ctx;
    
    bool recursive;
    bool ignore_case;
    bool invert_match;
    bool whole_word;
    bool whole_line;
    bool count_mode;
    bool list_files;
    bool show_line_num;
    
    int context_before;
    int context_after;
    int fuzzy_dist;
    
    bool use_simd;
} search_options_t;

typedef struct {
    search_options_t *opts;
    output_ctx_t *out_ctx;
    stats_t *stats;
} search_context_t;

void search_file(const char *path, const search_context_t *ctx);

#endif // GREPX_SEARCH_H
