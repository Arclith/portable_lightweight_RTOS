#ifndef THREAD_H
#define THREAD_H

#include "def.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 创建线程对象并加入就绪队列。
 * @param thread 线程对象存储地址。
 * @param name 线程名称。
 * @param entry 线程入口函数。
 * @param arg 传递给入口函数的参数。
 * @param priority 线程优先级。
 * @return true 创建成功；false 参数非法或资源不足。
 */
bool thread_init(thread_t *thread,
                   const char *name,
                   thread_entry_t entry,
                   void *arg,
                   uint8_t priority,
                   void *stack_addr,
                   uint32_t stack_size);

/**
 * @brief 让当前线程延时指定 tick 后再参与调度。
 * @param ticks 延时 tick 数。
 */
void thread_delay(uint32_t ticks);

/**
 * @brief 主动让出 CPU，触发一次调度。
 */
void thread_yield(void);


/**
 * @brief 应用线程初始化。
 */
void app_thread_init(void);

/**
 * @brief 应用线程入口函数。
 */
void main(void *arg);

/**
 * @brief 定时器线程初始化。
 */
void timer_thread_init();

/**
 * @brief 执行空闲任务。
 */
void idle(void *arg);

#ifdef __cplusplus
}
#endif

#endif /* THREAD_H */
