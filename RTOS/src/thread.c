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
 * @brief 初始化线程对象并加入就绪队列。
 * @param thread 指向要初始化的线程对象（thread_t）。
 * @param name 线程名称（仅存储指针，不复制数据）。
 * @param entry 线程入口函数（thread_entry_t）。
 * @param arg 传递给入口函数的参数指针。
 * @param priority 线程优先级，范围应小于 CONFIG_MAX_PRIORITIES。
 * @param stack_addr 线程栈缓冲区的起始地址（栈向下增长）。
 * @param stack_size 栈缓冲区大小，单位字节。
 * @return true 初始化并加入就绪队列成功；false 参数非法或资源不足。
 *
 * @note 成功返回后线程已处于就绪状态，等待调度器调度。若需要在创建
 * 时立即运行线程，请由调度器在适当时机进行首次上下文切换。
 */
bool thread_init(thread_t *thread,
                   const char *name,
                   thread_entry_t entry,
                   void *arg,
                   uint8_t priority,
                   void *stack_addr,
                   uint32_t stack_size)
{
    ASSERT(thread != NULL);
    ASSERT(entry != NULL);
    ASSERT(priority < CONFIG_MAX_PRIORITIES);
    ASSERT(kernel_obj.thread_counter < CONFIG_MAX_THREADS);

    memset(thread, 0, sizeof(*thread));
    memset(stack_addr,0xa5,stack_size);
    thread->tcb.name = name;
    thread->tcb.entry = entry;
    thread->tcb.arg = arg;
    thread->tcb.priority = priority;

    if (!port_stack_init(thread, stack_addr, stack_size, (void *)thread_exit_trap)) {
        return false;
    }

    thread->tcb.state = THREAD_READY;

    list_node_init(&thread->list);
    list_node_init(&thread->ipc_list);

    ready_list_push(&kernel_obj.ready_lists[priority], thread, priority);
    ++kernel_obj.thread_counter;
    return true;
}


void app_thread_init(void)
{
    static thread_t main_thread;
    static uint8_t main_stack[MAIN_THREAD_STACK_SIZE];

    thread_init(&main_thread, "main", main, NULL, 1, main_stack, sizeof(main_stack));

    static thread_t idle_thread;
    static uint8_t idle_stack[256];

    thread_init(&idle_thread, "idle", idle, NULL, 0, idle_stack, sizeof(idle_stack));
}

void idle(void *arg)
{
    (void)arg;
    while (1) {

    };
}

/**
 * @brief 让当前线程延时指定 tick 后再参与调度。
 * @param ticks 延时 tick 数。
 */
void thread_delay(uint32_t ticks)
{
    thread_t *current = get_current_thread();
    ASSERT(current != NULL);
    ASSERT(!is_in_interrupt());

    uint8_t level;
    level = interrupt_disable();

    current->tcb.wake_tick = get_tick() + ticks;
    current->tcb.state = THREAD_BLOCKED;
    ready_list_pop(&kernel_obj.ready_lists[current->tcb.priority],
                    current->tcb.priority);
    wait_thread_insert(current);
    interrupt_enable(level);
    schedule();
}

/**
 * @brief 主动让出 CPU，触发一次调度。
 */
void thread_yield(void)
{
    thread_t *current = get_current_thread();
    ASSERT(current != NULL);
    ASSERT(!is_in_interrupt());

    uint8_t level;
    level = interrupt_disable();
    current->tcb.state = THREAD_READY;
    /* 移动到同优先级就绪队列末尾 */
    ready_list_pop(&kernel_obj.ready_lists[current->tcb.priority], current->tcb.priority);
    ready_list_push(&kernel_obj.ready_lists[current->tcb.priority], current, current->tcb.priority);
    
    interrupt_enable(level);
    schedule();
}

