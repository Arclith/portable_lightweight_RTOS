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

/**
 * @brief kprintf 底层输出函数指针类型（接收已格式化的字符串）。
 */
typedef int (*kprintf_output_t)(const char *str);

/**
 * @brief 注册 kprintf 底层输出函数。
 * @param func 指向实际输出函数（如串口发送字符串）。
 */
void kprintf_register(kprintf_output_t func);

/**
 * @brief 内核格式化打印接口。
 * @param fmt 格式化字符串。
 * @return 打印字符数。
 */
int kprintf(const char *fmt, ...);

/**
 * @brief 断言失败处理函数。
 * @param file 断言失败的文件名。
 * @param line 断言失败的行号。
 */
void assert_failed(const char *file, uint32_t line, const char *expr);

/**
 * @brief 检查线程栈是否发生溢出。
 * @param thread 待检查的线程。
 * @return true 栈已溢出（栈底魔数被破坏）；false 栈正常。
 */
void thread_stack_overflow_check(const thread_t *thread);

/**
 * @brief 断言宏（DEBUG 模式生效）。
 */
#ifdef DEBUG
    #define ASSERT(expr) \
        do { \
            if (!(expr)) { \
                assert_failed(__FILE__, __LINE__, #expr); \
            } \
        } while (0)
#else
    #define ASSERT(expr)  ((void)0)
#endif

#ifdef __cplusplus
}
#endif

#endif /* SERVICE_H */
