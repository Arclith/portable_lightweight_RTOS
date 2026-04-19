#include "kernel.h"

/**
 * @brief 处理系统 tick：推进时间、唤醒线程并触发调度(需注册到系统tick中断)。
 */
void systick_handler(void)
{
    uint8_t level;
    level = interrupt_disable();
    ++kernel_obj.tick_counter;
    wait_thread_wake();
    interrupt_enable(level);
}


/**
 * @brief 按唤醒时间将线程插入延时等待队列。
 * @param thread 待插入线程。
 */
void wait_thread_insert(thread_t *thread)
{
    list_t *pos;
    thread_t *cursor;

    /* 如果队列为空，或者是需要永久等待的线程，直接插入到队尾 */
    if(thread->tcb.wake_tick < get_tick()) thread->tcb.wake_tick = WAIT_FOREVER;
    if (list_is_empty(&kernel_obj.wait_threads_list.head) || thread->tcb.wake_tick == WAIT_FOREVER) {
        list_push_back(&kernel_obj.wait_threads_list.head, &thread->list);
        return;
    }

    LIST_FOR_EACH(pos, &kernel_obj.wait_threads_list.head)
    {
        cursor = CONTAINER_OF(pos, thread_t, list);
        if (thread->tcb.wake_tick < cursor->tcb.wake_tick) {
            list_insert_between(pos->prev, pos, &thread->list);
            return;
        }
    }

    list_push_back(&kernel_obj.wait_threads_list.head, &thread->list);
}

/**
 * @brief 扫描延时队列并唤醒到期线程。
 */
void wait_thread_wake(void)
{
    list_t *pos;
    list_t *tmp;
    thread_t *thread;

    LIST_FOR_EACH_SAFE(pos, tmp, &kernel_obj.wait_threads_list.head)
    {
        thread = CONTAINER_OF(pos, thread_t, list);

        /*遇到未到期的线程直接结束遍历 */
        if (thread->tcb.wake_tick > get_tick()){
            schedule();
            break;
        }else{
            list_remove(&thread->list);
            thread->tcb.state = THREAD_READY;
            ready_list_push(&kernel_obj.ready_lists[thread->tcb.priority], thread, thread->tcb.priority);
        }
    }
}

#ifdef CONFIG_SOFT_TIMERS

void timer_thread_entry(void *arg)
{
    (void)arg;
    while (1) {
        thread_yield();
    }
}


/**
 * @brief 初始化内核定时器线程
 */
void timer_thread_init(void)
{
    static thread_t timer_thread;
    static uint8_t timer_thread_stack[256]; /* 伪代码：实际需要对接栈分配 */

    thread_init(&timer_thread,
                  "timer",
                  timer_thread_entry,
                  NULL,
                  0,
                  timer_thread_stack,
                  sizeof(timer_thread_stack)); /* 定时器线程通常最高优先级 */

}
#endif


