#include "stats.h"
#include "utils.h"
#include <stdio.h>
#include <string.h>

void stats_init(stats_t *s) {
    memset(s, 0, sizeof(stats_t));
    s->fastest_file_time = 1e18; // Very large
    pthread_mutex_init(&s->lock, NULL);
}

void stats_start(stats_t *s) {
    grepx_gettime(&s->start_time);
}

void stats_end(stats_t *s) {
    grepx_gettime(&s->end_time);
}

void stats_update_file(stats_t *s, const char *filename, double time_ms, uint64_t matches, size_t size) {
    pthread_mutex_lock(&s->lock);
    s->files_searched++;
    if (matches > 0) s->files_matched++;
    s->total_matches += matches;
    s->total_bytes += size;

    if (time_ms > s->slowest_file_time) {
        s->slowest_file_time = time_ms;
        strncpy(s->slowest_file, filename, sizeof(s->slowest_file) - 1);
    }
    if (time_ms < s->fastest_file_time) {
        s->fastest_file_time = time_ms;
        strncpy(s->fastest_file, filename, sizeof(s->fastest_file) - 1);
    }
    pthread_mutex_unlock(&s->lock);
}

void stats_print(const stats_t *s) {
    double total_time = (s->end_time.tv_sec - s->start_time.tv_sec) + 
                        (s->end_time.tv_nsec - s->start_time.tv_nsec) / 1e9;
    
    printf("\n--- Search Statistics ---\n");
    printf("Files searched: %llu\n", (unsigned long long)s->files_searched);
    printf("Files matched:  %llu\n", (unsigned long long)s->files_matched);
    printf("Total matches:  %llu\n", (unsigned long long)s->total_matches);
    
    if (s->files_searched > 0) {
        printf("Fastest file:   %s (%.3fms)\n", s->fastest_file, s->fastest_file_time);
        printf("Slowest file:   %s (%.3fms)\n", s->slowest_file, s->slowest_file_time);
    }
    
    printf("Search time:    %.3fs\n", total_time);
    if (total_time > 0) {
        printf("Throughput:     %.2f MB/s\n", (s->total_bytes / 1024.0 / 1024.0) / total_time);
    }
}
