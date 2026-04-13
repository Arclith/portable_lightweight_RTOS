#ifndef IRQ_H
#define IRQ_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 标记进入中断上下文并更新嵌套计数。
 */
void irq_enter(void);

/**
 * @brief 标记离开中断上下文并更新嵌套计数。
 */
void irq_leave(void);

/**
 * @brief 获取当前中断嵌套层级。
 * @return 嵌套层级计数值。
 */
uint32_t irq_nesting_level(void);

#ifdef __cplusplus
}
#endif

#endif /* IRQ_H */
