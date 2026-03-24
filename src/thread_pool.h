#ifndef GREPX_THREAD_POOL_H
#define GREPX_THREAD_POOL_H

#include <stddef.h>
#include <stdbool.h>
#include <pthread.h>

typedef void (*thread_func_t)(void *arg);

typedef struct thread_job {
    thread_func_t func;
    void *arg;
    struct thread_job *next;
} thread_job_t;

typedef struct {
    pthread_t *threads;
    size_t thread_count;
    thread_job_t *job_head;
    thread_job_t *job_tail;
    pthread_mutex_t lock;
    pthread_cond_t cond;
    bool stop;
} thread_pool_t;

void thread_pool_init(thread_pool_t *pool, size_t count);
void thread_pool_add_job(thread_pool_t *pool, thread_func_t func, void *arg);
void thread_pool_wait(thread_pool_t *pool); 
void thread_pool_destroy(thread_pool_t *pool);

#endif // GREPX_THREAD_POOL_H
