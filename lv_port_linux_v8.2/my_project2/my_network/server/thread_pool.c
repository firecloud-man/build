#include "thread_pool.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>

// 工作线程函数
static void *thread_pool_worker(void *threadpool) {
    thread_pool_t *pool = (thread_pool_t *)threadpool;
    thread_pool_task_t task;
    
    for (;;) {
        pthread_mutex_lock(&(pool->lock));
        
        // 等待条件变量：有任务或需要关闭
        while ((pool->count == 0) && (!pool->shutdown)) {
            pthread_cond_wait(&(pool->notify), &(pool->lock));
        }
        
        // 检查是否需要关闭
        // shutdown == 1: 立即关闭
        // shutdown == 2: 等待任务执行完关闭 (但此时 count 必须为 0)
        if ((pool->shutdown == 1) || 
            ((pool->shutdown == 2) && (pool->count == 0))) {
            break;
        }
        
        // 从队列头部取出任务
        task.function = pool->queue[pool->head].function;
        task.argument = pool->queue[pool->head].argument;
        
        pool->head = (pool->head + 1) % pool->queue_size;
        pool->count--;
        
        pthread_mutex_unlock(&(pool->lock));
        
        // 执行任务
        if (task.function) {
            (*(task.function))(task.argument);
        }
    }
    
    pool->started--;
    pthread_mutex_unlock(&(pool->lock));
    pthread_exit(NULL);
    return NULL;
}

// 创建线程池
thread_pool_t *thread_pool_create(int thread_count, int queue_size) {
    thread_pool_t *pool = NULL;
    int i;
    
    // 参数检查
    if (thread_count <= 0 || thread_count > 100 || queue_size <= 0 || queue_size > 1000) {
        return NULL;
    }
    
    // 分配内存
    if ((pool = (thread_pool_t *)malloc(sizeof(thread_pool_t))) == NULL) {
        return NULL;
    }
    
    // 初始化字段
    pool->thread_count = 0;
    pool->queue_size = queue_size;
    pool->head = pool->tail = pool->count = 0;
    pool->shutdown = pool->started = 0;
    
    // 分配线程数组
    pool->threads = (pthread_t *)malloc(sizeof(pthread_t) * thread_count);
    if (pool->threads == NULL) {
        free(pool);
        return NULL;
    }
    
    // 分配任务队列
    pool->queue = (thread_pool_task_t *)malloc(sizeof(thread_pool_task_t) * queue_size);
    if (pool->queue == NULL) {
        free(pool->threads);
        free(pool);
        return NULL;
    }
    
    // 初始化互斥锁和条件变量
    if ((pthread_mutex_init(&(pool->lock), NULL) != 0) ||
        (pthread_cond_init(&(pool->notify), NULL) != 0)) {
        if (pool->queue) free(pool->queue);
        if (pool->threads) free(pool->threads);
        free(pool);
        return NULL;
    }
    
    // 创建工作线程
    pthread_mutex_lock(&(pool->lock));
    for (i = 0; i < thread_count; i++) {
        if (pthread_create(&(pool->threads[i]), NULL, thread_pool_worker, (void *)pool) != 0) {
            pthread_mutex_unlock(&(pool->lock));
            thread_pool_destroy(&pool, 0);
            return NULL;
        }
        pool->thread_count++;
        pool->started++;
    }
    pthread_mutex_unlock(&(pool->lock));
    
    return pool;
}

// 向线程池添加任务
int thread_pool_add(thread_pool_t *pool, void (*function)(void *), void *argument) {
    int err = 0;
    int next;
    
    if (pool == NULL || function == NULL) {
        return -1;
    }
    
    if (pthread_mutex_lock(&(pool->lock)) != 0) {
        return -1;
    }
    
    // 检查是否已关闭
    if (pool->shutdown) {
        err = -1;
        goto out;
    }

    next = (pool->tail + 1) % pool->queue_size;
    
    // 检查队列是否已满
    if (pool->count == pool->queue_size) {
        err = -1;
        goto out;
    }
    
    // 添加任务到队列尾部
    pool->queue[pool->tail].function = function;
    pool->queue[pool->tail].argument = argument;
    pool->tail = next;
    pool->count++;
    
    // 通知一个等待的工作线程
    if (pthread_cond_signal(&(pool->notify)) != 0) {
        err = -1;
    }
    
out:
    pthread_mutex_unlock(&(pool->lock));
    return err;
}

// 销毁线程池
int thread_pool_destroy(thread_pool_t **pool, int flags) {
    int i, err = 0;
    
    if (pool == NULL || *pool == NULL) {
        return -1;
    }
    
    thread_pool_t *p = *pool;
    
    if (pthread_mutex_lock(&(p->lock)) != 0) {
        return -1;
    }
    
    // 已经关闭
    if (p->shutdown) {
        pthread_mutex_unlock(&(p->lock));
        return -1;
    }
    
    // 设置关闭标志 (1=立即, 2=优雅)
    p->shutdown = (flags == 0) ? 1 : 2;
    
    // 唤醒所有工作线程
    if (pthread_cond_broadcast(&(p->notify)) != 0) {
        pthread_mutex_unlock(&(p->lock));
        return -1;
    }
    
    pthread_mutex_unlock(&(p->lock));
    
    // 等待所有工作线程结束
    for (i = 0; i < p->thread_count; i++) {
        pthread_join(p->threads[i], NULL);
    }
    
    // 释放资源
    if (p->threads) {
        free(p->threads);
    }
    
    if (p->queue) {
        free(p->queue);
    }
    
    pthread_mutex_destroy(&(p->lock));
    pthread_cond_destroy(&(p->notify));
    
    free(p);
    *pool = NULL;
    
    return err;
}

// 获取线程池状态
int thread_pool_get_task_count(thread_pool_t *pool) {
    int count = 0;
    
    if (pool == NULL) {
        return -1;
    }
    
    if (pthread_mutex_lock(&(pool->lock)) != 0) {
        return -1;
    }
    
    count = pool->count;
    
    pthread_mutex_unlock(&(pool->lock));
    
    return count;
}