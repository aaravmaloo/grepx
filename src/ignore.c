#include "ignore.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define fnmatch(pat, str, flags) (strcmp(pat, str) == 0) // 
#else
#include <fnmatch.h>
#endif

void ignore_init(ignore_list_t *list) {
    list->head = NULL;
}

void ignore_load(ignore_list_t *list, const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) return;
    
    char line[512];
    while (fgets(line, sizeof(line), f)) {
        line[strcspn(line, "\r\n")] = 0;
        if (line[0] == '#' || line[0] == '\0') continue;
        
        ignore_node_t *node = malloc(sizeof(ignore_node_t));
        node->pattern = strdup(line);
        node->next = list->head;
        list->head = node;
    }
    fclose(f);
}

bool ignore_match(const ignore_list_t *list, const char *path) {
    // Check common defaults first
    if (strstr(path, "/.git/") || strstr(path, "\\.git\\") || 
        strstr(path, "/obj/") || strstr(path, "\\obj\\")) return true;

    ignore_node_t *curr = list->head;
    while (curr) {
        // Simple substring or fnmatch
#ifdef _WIN32
        if (strstr(path, curr->pattern)) return true;
#else
        if (fnmatch(curr->pattern, path, 0) == 0) return true;
#endif
        curr = curr->next;
    }
    return false;
}

void ignore_free(ignore_list_t *list) {
    ignore_node_t *curr = list->head;
    while (curr) {
        ignore_node_t *next = curr->next;
        free(curr->pattern);
        free(curr);
        curr = next;
    }
}
