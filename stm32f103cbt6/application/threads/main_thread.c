#include "kernel.h"
#include "stm32f1xx_hal.h"


void main(void *arg)
{
    (void)arg;

    /* 配置系统时钟（如果板级初始化/bootloader 已配置过，可根据需要移除） */
    SystemClock_Config();
    /* 将配置逻辑移动到单独函数，避免 main 中的分支 */
    Configure_SysTick_From_Config();

    while (1) {
        thread_yield();
    }
}