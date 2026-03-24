#ifndef GREPX_IGNORE_H
#define GREPX_IGNORE_H

#include <stdbool.h>

typedef struct ignore_node {
    char *pattern;
    struct ignore_node *next;
} ignore_node_t;

typedef struct {
    ignore_node_t *head;
} ignore_list_t;

void ignore_init(ignore_list_t *list);
void ignore_load(ignore_list_t *list, const char *path);
bool ignore_match(const ignore_list_t *list, const char *path);
void ignore_free(ignore_list_t *list);

#endif // GREPX_IGNORE_H
