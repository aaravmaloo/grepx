#include "thread_pool.h"
#include <stdlib.h>

static void *worker(void *arg) {
    thread_pool_t *pool = (thread_pool_t *)arg;
    while (true) {
        pthread_mutex_lock(&pool->lock);
        while (pool->job_head == NULL && !pool->stop) {
            pthread_cond_wait(&pool->cond, &pool->lock);
        }
        if (pool->stop && pool->job_head == NULL) {
            pthread_mutex_unlock(&pool->lock);
            break;
        }
        
        thread_job_t *job = pool->job_head;
        pool->job_head = job->next;
        if (pool->job_head == NULL) pool->job_tail = NULL;
        pthread_mutex_unlock(&pool->lock);
        
        job->func(job->arg);
        free(job);
    }
    return NULL;
}

void thread_pool_init(thread_pool_t *pool, size_t count) {
    pool->thread_count = count;
    pool->threads = malloc(sizeof(pthread_t) * count);
    pool->job_head = pool->job_tail = NULL;
    pool->stop = false;
    pthread_mutex_init(&pool->lock, NULL);
    pthread_cond_init(&pool->cond, NULL);
    
    for (size_t i = 0; i < count; i++) {
        pthread_create(&pool->threads[i], NULL, worker, pool);
    }
}

void thread_pool_add_job(thread_pool_t *pool, thread_func_t func, void *arg) {
    thread_job_t *job = malloc(sizeof(thread_job_t));
    job->func = func;
    job->arg = arg;
    job->next = NULL;
    
    pthread_mutex_lock(&pool->lock);
    if (pool->job_tail) {
        pool->job_tail->next = job;
        pool->job_tail = job;
    } else {
        pool->job_head = pool->job_tail = job;
    }
    pthread_cond_signal(&pool->cond);
    pthread_mutex_unlock(&pool->lock);
}

void thread_pool_destroy(thread_pool_t *pool) {
    pthread_mutex_lock(&pool->lock);
    pool->stop = true;
    pthread_cond_broadcast(&pool->cond);
    pthread_mutex_unlock(&pool->lock);
    
    for (size_t i = 0; i < pool->thread_count; i++) {
        pthread_join(pool->threads[i], NULL);
    }
    
    free(pool->threads);
    pthread_mutex_destroy(&pool->lock);
    pthread_cond_destroy(&pool->cond);
}
