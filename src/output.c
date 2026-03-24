#include "output.h"
#include <stdio.h>
#include <string.h>

#define ANSI_COLOR_RED     "\x1b[31m"
#define ANSI_COLOR_GREEN   "\x1b[32m"
#define ANSI_COLOR_YELLOW  "\x1b[33m"
#define ANSI_COLOR_BLUE    "\x1b[34m"
#define ANSI_COLOR_MAGENTA "\x1b[35m"
#define ANSI_COLOR_CYAN    "\x1b[36m"
#define ANSI_COLOR_RESET   "\x1b[0m"
#define ANSI_BOLD          "\x1b[1m"

static void escape_json_string(const char *s, size_t len) {
    for (size_t i = 0; i < len; i++) {
        switch (s[i]) {
            case '\"': printf("\\\""); break;
            case '\\': printf("\\\\"); break;
            case '\b': printf("\\b"); break;
            case '\f': printf("\\f"); break;
            case '\n': printf("\\n"); break;
            case '\r': printf("\\r"); break;
            case '\t': printf("\\t"); break;
            default:
                if ((unsigned char)s[i] < 32) {
                    printf("\\u%04x", s[i]);
                } else {
                    putchar(s[i]);
                }
        }
    }
}

void output_match(const output_ctx_t *ctx, const match_t *m) {
    if (ctx->lock) pthread_mutex_lock(ctx->lock);
    if (ctx->json) {
        printf("{%s\"file\":\"", ctx->json_pretty ? "\n  " : "");
        escape_json_string(ctx->filename, strlen(ctx->filename));
        printf("\",%s\"line\":%zu,%s\"col\":%zu,%s\"match\":\"", 
               ctx->json_pretty ? "\n  " : " ", m->line_num,
               ctx->json_pretty ? "\n  " : " ", m->start + 1,
               ctx->json_pretty ? "\n  " : " ");
        escape_json_string(m->line + m->start, m->end - m->start);
        printf("\",%s\"context\":\"", ctx->json_pretty ? "\n  " : " ");
        escape_json_string(m->line, m->line_len);
        printf("\"%s}\n", ctx->json_pretty ? "\n" : "");
        return;
    }

    if (ctx->color) {
        printf(ANSI_COLOR_MAGENTA "%s" ANSI_COLOR_RESET ":", ctx->filename);
        printf(ANSI_COLOR_GREEN "%zu" ANSI_COLOR_RESET ":", m->line_num);
        
        // Print line with highlighted match
        fwrite(m->line, 1, m->start, stdout);
        printf(ANSI_COLOR_RED ANSI_BOLD);
        fwrite(m->line + m->start, 1, m->end - m->start, stdout);
        printf(ANSI_COLOR_RESET);
        fwrite(m->line + m->end, 1, m->line_len - m->end, stdout);
        putchar('\n');
    } else {
        printf("%s:%zu:", ctx->filename, m->line_num);
        fwrite(m->line, 1, m->line_len, stdout);
        putchar('\n');
    }
    if (ctx->lock) pthread_mutex_unlock(ctx->lock);
}

void output_file_only(const output_ctx_t *ctx, const char *filename) {
    if (ctx->lock) pthread_mutex_lock(ctx->lock);
    if (ctx->color) {
        printf(ANSI_COLOR_MAGENTA "%s" ANSI_COLOR_RESET "\n", filename);
    } else {
        printf("%s\n", filename);
    }
    if (ctx->lock) pthread_mutex_unlock(ctx->lock);
}

void output_count(const output_ctx_t *ctx, size_t count) {
    if (ctx->lock) pthread_mutex_lock(ctx->lock);
    if (ctx->filename) {
        if (ctx->color) {
            printf(ANSI_COLOR_MAGENTA "%s" ANSI_COLOR_RESET ":", ctx->filename);
        } else {
            printf("%s:", ctx->filename);
        }
    }
    printf("%zu\n", count);
    if (ctx->lock) pthread_mutex_unlock(ctx->lock);
}
