#include <string.h>

#include "kernel.h"

kernel_state_t kernel_state;

/**
 * @brief 初始化就绪队列与等待队列链表头。
 */
void lists_init(void)
{
    for (uint32_t p = 0; p < CONFIG_MAX_PRIORITIES; ++p) {
        list_init(&kernel_state.ready_lists[p].head);
    }

    list_init(&kernel_state.wait_threads_list.head);
}

/**
 * @brief 初始化内核全局状态。
 */
void init_kernel(void)
{
  //  memset(&kernel_state, 0, sizeof(kernel_state));
    lists_init();
}

/**
 * @brief 启动内核并执行统一初始化编排。
 *
 * 执行顺序：
 * 1) 关中断，防止初始化期间被抢占。
 * 2) 初始化内核核心状态；
 * 3) 调用板级初始化、系统节拍定时器初始化、应用初始化。
 * 4) 标记内核已启动并开中断。
 * 5) 进入调度。
 */
void startup(void)
{
    uint8_t level;

    level = interrupt_disable();

    init_kernel();

    board_init();


#ifdef CONFIG_SOFT_TIMERS
    soft_timer_init();

    timer_thread_init();
#endif

    app_thread_init();

    interrupt_enable(level);

    schedule();


}

/**
 * @brief 获取当前已创建线程数量。
 * @return 线程计数值。
 */
uint32_t thread_count(void)
{
    return kernel_state.thread_counter;
}

/**
 * @brief 获取当前运行线程。
 * @return 当前线程指针；若尚未调度则为 NULL。
 */
thread_t *get_current_thread(void)
{
    return kernel_state.current_thread;
}




/**
 * @brief 获取当前的系统 tick 计数
 * @return 当前 tick 值。
 */
uint32_t get_tick(void)
{
    return kernel_state.tick_counter;
}


/**
 * @brief 判断当前是否处于中断上下文中
 * @return true 处于中断上下文，false 不处于。
 */
bool is_in_interrupt(void)
{
    return kernel_state.in_interrupt;
}