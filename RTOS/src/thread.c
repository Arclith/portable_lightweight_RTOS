

#include <string.h>
#include "kernel.h"

static void thread_exit_trap(void *arg)
{
    (void)arg;
    while (1) {
        thread_yield();
    }
}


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
                   uint32_t stack_size)
{
    if (thread == NULL || entry == NULL) {
        return false;
    }

    if (priority >= CONFIG_MAX_PRIORITIES) {
        return false;
    }

    if (kernel_state.thread_counter >= CONFIG_MAX_THREADS) {
        return false;
    }

    memset(thread, 0, sizeof(*thread));
    thread->tcb.name = name;
    thread->tcb.entry = entry;
    thread->tcb.arg = arg;
    thread->tcb.priority = priority;

    if (!port_stack_init(thread, stack_addr, stack_size, (void *)thread_exit_trap)) {
        return false;
    }

    thread->tcb.state = THREAD_READY;

    list_node_init(&thread->list);

    ready_list_push(&kernel_state.ready_lists[priority], thread, priority);
    ++kernel_state.thread_counter;
    return true;
}


void app_thread_init(void)
{
    static thread_t main_thread;
    static uint8_t main_stack[256];

    thread_init(&main_thread, "main", main, NULL, 1, main_stack, sizeof(main_stack));
}

void main(void *arg) __attribute__((weak));
void main(void *arg)
{
    (void)arg;
    while (1) {
        thread_yield();
    }
}

/**
 * @brief 让当前线程延时指定 tick 后再参与调度。
 * @param ticks 延时 tick 数。
 */
void thread_delay(uint32_t ticks)
{
    if (get_current_thread() == NULL) {
        return;
    }

    interrupt_disable();

    get_current_thread()->tcb.wake_tick = get_tick() + ticks;
    get_current_thread()->tcb.state = THREAD_BLOCKED;
    wait_thread_insert(get_current_thread());
    interrupt_enable();
    schedule();
}

/**
 * @brief 主动让出 CPU，触发一次调度。
 */
void thread_yield(void)
{
    if (get_current_thread() == NULL) {
        return;
    }

    interrupt_disable();
    get_current_thread()->tcb.state = THREAD_READY;
    interrupt_enable();
    schedule();
}

