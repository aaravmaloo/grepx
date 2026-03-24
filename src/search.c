#include "search.h"
#include "utils.h"
#include "simd.h"
#include "fuzzy.h"
#include "stats.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>

static bool is_word_char(char c) {
    return isalnum(c) || c == '_';
}

void search_file(const char *path, const search_context_t *ctx) {
    struct timespec start, end;
    grepx_gettime(&start);

    mapped_file_t mf = map_file(path);
    if (!mf.ptr) return;

    if (is_binary(mf.ptr, mf.size)) {
        unmap_file(mf);
        return;
    }

    const char *data = (const char *)mf.ptr;
    size_t size = mf.size;
    size_t line_num = 1;
    size_t match_count = 0;
    
    output_ctx_t fctx = *ctx->out_ctx;
    fctx.filename = path;

    const char *line_start = data;
    while (line_start < data + size) {
        const char *line_end = memchr(line_start, '\n', (data + size) - line_start);
        if (!line_end) line_end = data + size;
        
        size_t line_len = line_end - line_start;
        size_t m_start = 0, m_end = 0;
        bool found = false;

        if (ctx->opts->fuzzy_dist > 0) {
            found = fuzzy_match(line_start, line_len, ctx->opts->pattern, ctx->opts->pattern_len, ctx->opts->fuzzy_dist, &m_start, &m_end);
        } else if (ctx->opts->use_simd) {
            const char *res = simd_strstr(line_start, line_len, ctx->opts->pattern, ctx->opts->pattern_len);
            if (res) {
                found = true;
                m_start = res - line_start;
                m_end = m_start + ctx->opts->pattern_len;
            }
        } else {
            found = regex_match(ctx->opts->regex_ctx, line_start, line_len, &m_start, &m_end);
        }

        if (found) {
            if (ctx->opts->whole_line && (m_start != 0 || m_end != line_len)) {
                found = false;
            } else if (ctx->opts->whole_word) {
                bool start_ok = (m_start == 0 || !is_word_char(line_start[m_start - 1]));
                bool end_ok = (m_end == line_len || !is_word_char(line_start[m_end]));
                if (!start_ok || !end_ok) found = false;
            }
        }

        if (ctx->opts->invert_match) found = !found;

        if (found) {
            match_count++;
            if (ctx->opts->list_files) {
                output_file_only(&fctx, path);
                break;
            }
            if (!ctx->opts->count_mode) {
                match_t m = {line_start, line_len, line_num, m_start, m_end};
                output_match(&fctx, &m);
            }
        }

        line_start = line_end + 1;
        line_num++;
    }

    if (ctx->opts->count_mode && match_count > 0) {
        output_count(&fctx, match_count);
    }

    grepx_gettime(&end);
    double elapsed = (double)(end.tv_sec - start.tv_sec) * 1000.0 + (double)(end.tv_nsec - start.tv_nsec) / 1e6;
    
    stats_update_file(ctx->stats, path, elapsed, match_count, size);

    unmap_file(mf);
}
