#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <getopt.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <pthread.h>
#include "search.h"
#include "thread_pool.h"
#include "ignore.h"
#include "simd.h"
#include "utils.h"

#ifdef _WIN32
#include <windows.h>
#include <io.h>
#define isatty _isatty
#else
#include <unistd.h>
#endif

typedef struct {
    char path[512];
    search_context_t *ctx;
} job_arg_t;

static ignore_list_t global_ignore;
static thread_pool_t pool;
static bool use_pool = false;

static void search_job(void *arg) {
    job_arg_t *j = (job_arg_t *)arg;
    search_file(j->path, j->ctx);
    free(j);
}

static void walk_dir(const char *path, search_context_t *ctx) {
    if (ignore_match(&global_ignore, path)) return;

    struct stat st;
    if (stat(path, &st) != 0) return;

    if (S_ISDIR(st.st_mode)) {
        if (!ctx->opts->recursive && ctx->stats->files_searched > 0) return;
        
        DIR *dir = opendir(path);
        if (!dir) return;

        struct dirent *entry;
        while ((entry = readdir(dir)) != NULL) {
            if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) continue;
            
            char full_path[1024];
            snprintf(full_path, sizeof(full_path), "%s/%s", path, entry->d_name);
            walk_dir(full_path, ctx);
        }
        closedir(dir);
    } else if (S_ISREG(st.st_mode)) {
        if (use_pool) {
            job_arg_t *j = malloc(sizeof(job_arg_t));
            strncpy(j->path, path, sizeof(j->path) - 1);
            j->ctx = ctx;
            thread_pool_add_job(&pool, search_job, j);
        } else {
            search_file(path, ctx);
        }
    }
}

static void usage() {
    printf("Usage: grepx [OPTIONS] PATTERN [FILE...]\n");
    printf("Options:\n");
    printf("  -i  Case insensitive\n");
    printf("  -r  Recursive search\n");
    printf("  -n  Show line numbers\n");
    printf("  -c  Count matches\n");
    printf("  -l  List matching files only\n");
    printf("  -v  Invert match\n");
    printf("  -w  Whole word match\n");
    printf("  -x  Whole line match\n");
    printf("  --json       JSON output\n");
    printf("  --fuzzy N    Fuzzy match with distance N\n");
    printf("  --threads N  Use N threads (default: nproc)\n");
    printf("  --stats      Show statistics\n");
}

int main(int argc, char *argv[]) {
    search_options_t opts = {0};
    output_ctx_t out_ctx = {0};
    stats_t stats;
    stats_init(&stats);
    
    int num_threads = 1;
#ifdef _WIN32
    SYSTEM_INFO sysinfo;
    GetSystemInfo(&sysinfo);
    num_threads = sysinfo.dwNumberOfProcessors;
#else
    num_threads = sysconf(_SC_NPROCESSORS_ONLN);
#endif
    bool show_stats = false;

    static struct option long_options[] = {
        {"json", no_argument, 0, 'j'},
        {"fuzzy", required_argument, 0, 'z'},
        {"stats", no_argument, 0, 's'},
        {"threads", required_argument, 0, 't'},
        {"recursive", no_argument, 0, 'r'},
        {0, 0, 0, 0}
    };

    int opt;
    while ((opt = getopt_long(argc, argv, "irnclvwxe:f:z:st:", long_options, NULL)) != -1) {
        switch (opt) {
            case 'i': opts.ignore_case = true; break;
            case 'r': opts.recursive = true; break;
            case 'n': opts.show_line_num = true; break;
            case 'c': opts.count_mode = true; break;
            case 'l': opts.list_files = true; break;
            case 'v': opts.invert_match = true; break;
            case 'w': opts.whole_word = true; break;
            case 'x': opts.whole_line = true; break;
            case 'j': out_ctx.json = true; break;
            case 'z': opts.fuzzy_dist = atoi(optarg); break;
            case 's': show_stats = true; break;
            case 't': num_threads = atoi(optarg); break;
            default: usage(); return 2;
        }
    }

    if (optind >= argc) {
        usage();
        return 2;
    }

    opts.pattern = argv[optind++];
    opts.pattern_len = strlen(opts.pattern);
    opts.use_simd = (opts.fuzzy_dist == 0 && is_literal(opts.pattern));

    regex_ctx_t regex_ctx;
    if (!opts.use_simd && opts.fuzzy_dist == 0) {
        if (regex_compile(&regex_ctx, opts.pattern, opts.ignore_case) != 0) {
            fprintf(stderr, "Invalid regex: %s\n", opts.pattern);
            return 2;
        }
        opts.regex_ctx = &regex_ctx;
    }

    ignore_init(&global_ignore);
    ignore_load(&global_ignore, ".gitignore");
    ignore_load(&global_ignore, ".grepxignore");

    search_context_t ctx = {&opts, &out_ctx, &stats};
    out_ctx.color = isatty(fileno(stdout));
    
    pthread_mutex_t out_lock;
    pthread_mutex_init(&out_lock, NULL);
    out_ctx.lock = &out_lock;

    if (num_threads > 1) {
        use_pool = true;
        thread_pool_init(&pool, num_threads);
    }

    stats_start(&stats);

    if (optind == argc) {
        walk_dir(".", &ctx);
    } else {
        while (optind < argc) {
            walk_dir(argv[optind++], &ctx);
        }
    }

    if (use_pool) {
        thread_pool_destroy(&pool);
    }

    stats_end(&stats);
    if (show_stats) stats_print(&stats);

    if (!opts.use_simd && opts.fuzzy_dist == 0) {
        regex_free(&regex_ctx);
    }
    ignore_free(&global_ignore);
    pthread_mutex_destroy(&out_lock);

    return (stats.total_matches > 0) ? 0 : 1;
}
