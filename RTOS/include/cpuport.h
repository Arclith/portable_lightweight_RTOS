#ifndef PORT_H
#define PORT_H

#include "def.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 开中断。
 */
void interrupt_enable(void);

/**
 * @brief 关中断。
 */
void interrupt_disable(void);

/**
 * @brief 执行空闲任务。
 */
void idle(void);

/**
 * @brief 板级初始化钩子（时钟、内存、基础外设）。
 */
void board_init(void);

/**
 * @brief 软件定时器初始化。
 */
void soft_timer_init(void);

/**
 * @brief 启动首个线程。
 */
void start_first_thread(thread_t *to);

/**
 * @brief 中断中执行上下文切换。
 * @param from 当前线程。
 * @param to 目标线程。
 */
void context_switch_interrupt(thread_t *from, thread_t *to);

/**
 * @brief 执行线程上下文切换。
 * @param from 当前线程。
 * @param to 目标线程。
 */
void context_switch(thread_t *from, thread_t *to);

/**
 * @brief 按当前架构规则初始化线程初始栈帧。
 * @param thread 线程对象。
 * @param stack_addr 栈起始地址。
 * @param stack_size 栈大小（字节）。
 * @param thread_exit 线程退出时跳转的兜底入口地址。
 * @return true 初始化成功；false 参数非法或栈空间不足。
 */
bool port_stack_init(thread_t *thread, void *stack_addr, uint32_t stack_size, void *thread_exit);

#ifdef __cplusplus
}
#endif

#endif /* PORT_H */
