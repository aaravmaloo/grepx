#ifndef GREPX_STATS_H
#define GREPX_STATS_H

#include <stddef.h>
#include <time.h>
#include <stdint.h>
#include <pthread.h>

typedef struct {
    uint64_t files_searched;
    uint64_t files_matched;
    uint64_t total_matches;
    uint64_t total_bytes;
    struct timespec start_time;
    struct timespec end_time;
    
    char slowest_file[512];
    double slowest_file_time;
    char fastest_file[512];
    double fastest_file_time;
    pthread_mutex_t lock;
} stats_t;

void stats_init(stats_t *s);
void stats_start(stats_t *s);
void stats_end(stats_t *s);
void stats_update_file(stats_t *s, const char *filename, double time_ms, uint64_t matches, size_t size);
void stats_print(const stats_t *s);

#endif // GREPX_STATS_H
