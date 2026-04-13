#ifndef SERVICE_H
#define SERVICE_H

#include "def.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 初始化就绪队列与等待队列链表头。
 */
void lists_init(void);

/**
 * @brief 初始化内核全局状态。
 */
void init_kernel(void);

/**
 * @brief 入口函数。
 */
void startup(void);

/**
 * @brief 获取当前已创建线程数量。
 * @return 线程计数值。
 */
uint32_t thread_count(void);

/**
 * @brief 获取当前运行线程。
 * @return 当前线程指针；若尚未调度则为 NULL。
 */
thread_t *get_current_thread(void);

/**
 * @brief 获取当前的系统 tick 计数
 * @return 当前 tick 值。
 */
uint32_t get_tick(void);


/**
 * @brief 判断当前是否处于中断上下文中
 * @return true 处于中断上下文，false 不处于。
 */
bool is_in_interrupt(void);

#ifdef __cplusplus
}
#endif

#endif /* SERVICE_H */
