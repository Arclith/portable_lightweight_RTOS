#include "kernel.h"

/**
 * @brief 标记进入中断上下文并更新嵌套计数。
 */
void irq_enter(void)
{
    uint8_t level;
    level = interrupt_disable();
    ++kernel_obj.irq_nesting;
    kernel_obj.in_interrupt = true;
    interrupt_enable(level);
}

/**
 * @brief 标记离开中断上下文并更新嵌套计数。
 */
void irq_leave(void)
{
    uint8_t level;
    level = interrupt_disable();
    if (kernel_obj.irq_nesting > 0u) {
        --kernel_obj.irq_nesting;
        if (kernel_obj.irq_nesting == 0u) {
            kernel_obj.in_interrupt = false;
        }
    }
    interrupt_enable(level);
}

/**
 * @brief 获取当前中断嵌套层级。
 * @return 嵌套层级计数值。
 */
uint32_t irq_nesting_level(void)
{
    return kernel_obj.irq_nesting;
}
