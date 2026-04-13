/* STM32F103CBT6 板级初始化。
 * 最小实现：执行 CMSIS/System 初始化和 HAL 初始化。
 * 内核可能会自行配置 SysTick（或依赖 HAL 的 tick）。
 */

#include "stm32f1xx_hal.h"
#include "cpuport.h"
/* 使用内核配置项来设置 systick 频率 */
#include "config.h"

static void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    /* Enable HSE and configure PLL to reach 72 MHz (HSE = 8 MHz * 9) */
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState = RCC_HSE_ON;
    RCC_OscInitStruct.HSIState = RCC_HSI_ON;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;

    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
    {
        /* 如果配置失败，循环以便调试 */
        while (1) { ; }
    }

    /* Select PLL as system clock source and configure the HCLK, PCLK1 and PCLK2
       dividers */
    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
                                | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2; /* APB1 max 36 MHz */
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
    {
        while (1) { ; }
    }
}

/**
 * @brief 重定义 HAL 的 tick 初始化函数，使 HAL_Init() 时使用 CONFIG_TICK_HZ。
 *        通过实现此函数来替代在 main 或 board 中手动调用 SysTick 配置。
 * @param TickPriority Tick 中断优先级
 * @retval HAL status
 */
HAL_StatusTypeDef HAL_InitTick(uint32_t TickPriority)
{
    uint32_t reload;

    /* 使用内核配置的滴答频率 CONFIG_TICK_HZ（每秒滴答数）来计算
       SysTick 的重装载值：每次中断间隔为 SystemCoreClock / CONFIG_TICK_HZ。
       检查 CONFIG_TICK_HZ 合法性以避免除 0。 */
    if ((uint32_t)CONFIG_TICK_HZ == 0U)
    {
        return HAL_ERROR;
    }

    reload = SystemCoreClock / (uint32_t)CONFIG_TICK_HZ;

    if (HAL_SYSTICK_Config(reload) > 0U)
    {
        return HAL_ERROR;
    }

    if (TickPriority < (1UL << __NVIC_PRIO_BITS))
    {
        HAL_NVIC_SetPriority(SysTick_IRQn, TickPriority, 0U);
        extern uint32_t uwTickPrio;
        uwTickPrio = TickPriority;
    }
    else
    {
        return HAL_ERROR;
    }

    return HAL_OK;
}


void board_init(void)
{

	SystemClock_Config();

	HAL_Init();


}


/* 将内核的 systick_handler 注册到 SysTick 中断处理程序 */
void SysTick_Handler(void)
{
    /* 标记进入中断上下文 */
    irq_enter();

    /* 让 HAL 更新其内部 tick（如果使用 HAL） */
#ifdef HAL_MODULE_ENABLED
    HAL_IncTick();
#endif

    /* 运行内核的 systick 处理逻辑 */
    systick_handler();

    /* 离开中断上下文 */
    irq_leave();
}

