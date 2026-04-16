#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "def.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 将线程插入就绪队列并设置位图。
 * @param list 就绪队列。
 * @param thread 线程对象。
 * @param priority 线程优先级。
 */
void ready_list_push(ready_list_t *list, thread_t *thread, uint8_t priority);

/**
 * @brief 从指定优先级就绪队列弹出线程。
 * @param list 就绪队列。
 * @param priority 优先级。
 * @return 弹出的线程；若队列为空返回 NULL。
 */
thread_t *ready_list_pop(ready_list_t *list, uint8_t priority);

/**
 * @brief 获取指定优先级就绪队列的头部线程。
 * @param list 就绪队列。
 * @return 队列头部线程；若队列为空返回 NULL。
 */
thread_t *ready_list_top(ready_list_t *list);

/**
 * @brief 获取当前最高可运行优先级。
 * @return 最高优先级；若无就绪线程返回 -1。
 */
uint8_t highest_ready_priority(void);

/**
 * @brief 执行一次调度流程。
 */
void schedule(void);

#ifdef __cplusplus
}
#endif

#endif /* SCHEDULER_H */
