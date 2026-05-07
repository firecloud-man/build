#ifndef THREAD_POOL_H
#define THREAD_POOL_H

#include <pthread.h>
#include <stddef.h>

// 任务结构体
typedef struct {
    void (*function)(void *);  // 任务函数指针
    void *argument;           // 任务参数
} thread_pool_task_t;

// 线程池结构体
typedef struct {
    pthread_mutex_t lock;     // 互斥锁，保护任务队列
    pthread_cond_t notify;    // 条件变量，通知工作线程
    pthread_t *threads;       // 工作线程数组
    thread_pool_task_t *queue;// 任务队列
    int thread_count;         // 线程数量
    int queue_size;           // 队列容量
    int head;                 // 队列头部索引
    int tail;                 // 队列尾部索引
    int count;                // 当前任务数量
    int shutdown;             // 关闭标志：0=运行，1=立即关闭，2=优雅关闭
    int started;              // 已启动的线程数
} thread_pool_t;

// 创建线程池
// thread_count: 线程数量
// queue_size: 任务队列容量
// 返回: 成功返回线程池指针，失败返回NULL
thread_pool_t *thread_pool_create(int thread_count, int queue_size);

// 向线程池添加任务
// pool: 线程池指针
// function: 任务函数
// argument: 任务参数（会被复制，需要外部管理内存）
// 返回: 0=成功，-1=失败
int thread_pool_add(thread_pool_t *pool, void (*function)(void *), void *argument);

// 销毁线程池
// pool: 线程池指针（会被释放并置为NULL）
// flags: 0=立即关闭，1=等待所有任务完成
// 返回: 0=成功，-1=失败
int thread_pool_destroy(thread_pool_t **pool, int flags);

// 获取线程池状态
// pool: 线程池指针
// 返回: 当前队列中的任务数量
int thread_pool_get_task_count(thread_pool_t *pool);

#endif // THREAD_POOL_H