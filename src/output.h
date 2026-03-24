#ifndef GREPX_OUTPUT_H
#define GREPX_OUTPUT_H

#include <stddef.h>
#include <stdbool.h>
#include <pthread.h>

typedef struct {
    const char *line;
    size_t line_len;
    size_t line_num;
    size_t start;
    size_t end;
} match_t;

typedef struct {
    const char *filename;
    bool color;
    bool json;
    bool json_pretty;
    pthread_mutex_t *lock;
} output_ctx_t;

void output_match(const output_ctx_t *ctx, const match_t *m);
void output_file_only(const output_ctx_t *ctx, const char *filename);
void output_count(const output_ctx_t *ctx, size_t count);

#endif // GREPX_OUTPUT_H
