#include "kernel.h"

/**
 * @brief 获取就绪位图的有效掩码。
 * @return 有效优先级范围对应的位掩码。
 */
static inline uint32_t ready_bitmap_valid_mask(void)
{
#if CONFIG_MAX_PRIORITIES >= 32u
    return 0xFFFFFFFFu;
#else
    return (1u << CONFIG_MAX_PRIORITIES) - 1u;
#endif
}

/**
 * @brief 设置指定优先级在就绪位图中的标志位。
 * @param priority 优先级编号。
 */
static inline void ready_bitmap_set(uint8_t priority)
{
    kernel_obj.ready_bitmap |= (1u << (priority));
}

/**
 * @brief 当指定优先级就绪链表为空时清除对应位图位。
 * @param priority 优先级编号。
 * @param list 对应优先级的就绪链表。
 */
static inline void ready_bitmap_clear_if_empty(uint8_t priority, const ready_list_t *list)
{
    if (list_is_empty(&list->head)) {
        kernel_obj.ready_bitmap &= ~(1u << priority);
    }
}

/**
 * @brief 将线程插入指定优先级就绪链表，并更新就绪位图。
 * @param list 目标就绪链表。
 * @param thread 待插入线程。
 * @param priority 线程优先级。
 */
void ready_list_push(ready_list_t *list, thread_t *thread, uint8_t priority)
{
    list_push_back(&list->head, &thread->list);
    ready_bitmap_set(priority);
}

/**
 * @brief 从指定优先级就绪链表弹出一个线程，并维护位图状态。
 * @param list 目标就绪链表。
 * @param priority 对应优先级。
 * @return 弹出的线程指针；若链表为空返回 NULL。
 */
thread_t *ready_list_pop(ready_list_t *list, uint8_t priority)
{
    list_t *node = list_pop_front(&list->head);
    if (node == NULL) {
        return NULL;
    }

    ready_bitmap_clear_if_empty(priority, list);

    return CONTAINER_OF(node, thread_t, list);
}

/**
 * @brief 获取就绪链表的头部线程。
 * @param list 目标就绪链表。
 * @return 头部线程指针；若链表为空返回 NULL。
 */
thread_t *ready_list_top(ready_list_t *list)
{
    list_t *node = list_front(&list->head);
    if (node == NULL) {
        return NULL;
    }
    return CONTAINER_OF(node, thread_t, list);
}

/**
 * @brief 获取当前最高可运行优先级。
 * @return 最高优先级索引；若无可运行线程返回 -1。
 */
uint8_t highest_ready_priority(void)
{
    uint32_t bitmap = kernel_obj.ready_bitmap & ready_bitmap_valid_mask();

    if (bitmap == 0u) {
        return -1;
    }

#if defined(CONFIG_READY_BITMAP_USE_CLZ) && (defined(__GNUC__) || defined(__clang__))
    return (int)(31u - (uint32_t)__builtin_clz(bitmap));
#else
    static const uint8_t msb_in_nibble[16] = {
        0u, 0u, 1u, 1u,
        2u, 2u, 2u, 2u,
        3u, 3u, 3u, 3u,
        3u, 3u, 3u, 3u
    };

    uint8_t b3 = (uint8_t)(bitmap >> 24);
    uint8_t b2 = (uint8_t)(bitmap >> 16);
    uint8_t b1 = (uint8_t)(bitmap >> 8);
    uint8_t b0 = (uint8_t)bitmap;
    uint8_t hi;

    if (b3 != 0u) {
        hi = (uint8_t)(b3 >> 4);
        return 24 + (int)((hi != 0u) ? (4u + msb_in_nibble[hi]) : msb_in_nibble[b3 & 0x0Fu]);
    }

    if (b2 != 0u) {
        hi = (uint8_t)(b2 >> 4);
        return 16 + (int)((hi != 0u) ? (4u + msb_in_nibble[hi]) : msb_in_nibble[b2 & 0x0Fu]);
    }

    if (b1 != 0u) {
        hi = (uint8_t)(b1 >> 4);
        return 8 + (int)((hi != 0u) ? (4u + msb_in_nibble[hi]) : msb_in_nibble[b1 & 0x0Fu]);
    }

    hi = (uint8_t)(b0 >> 4);
    return (int)((hi != 0u) ? (4u + msb_in_nibble[hi]) : msb_in_nibble[b0 & 0x0Fu]);
#endif
}

/**
 * @brief 执行一次调度。
 */
void schedule(void)
{
    uint8_t prio;
    uint8_t level;
    thread_t *current;
    thread_t *thread;

    level = interrupt_disable();
    current = get_current_thread();
    prio = highest_ready_priority();

    /*当前线程是空表明是第一次调度*/
    if (current == NULL) {
        
        /* 获取最高优先级的线程作为第一个运行的线程 */
        thread = ready_list_top(&kernel_obj.ready_lists[prio]);
        thread->tcb.state = THREAD_RUNNING;
        kernel_obj.current_thread = thread;
 
    interrupt_enable(level);
    start_first_thread(thread);
    return; 
    }

    /* 检查当前线程栈是否溢出 */
    thread_stack_overflow_check(current);


    /*如果当前线程处于运行态且优先级高于或等于就绪链表中最高优先级线程的优先级，则返回*/
    if ( current->tcb.state == THREAD_RUNNING && prio <= (int)current->tcb.priority) {
        interrupt_enable(level);
        return;
    }
    
    /*从就绪链表中获取最高优先级线程*/
    thread = ready_list_top(&kernel_obj.ready_lists[prio]);
    thread->tcb.state = THREAD_RUNNING;

    /*如果当前优先级处于运行态则移到同优先级链表的末尾*/
    if (current->tcb.state == THREAD_RUNNING) {
        current->tcb.state = THREAD_READY;
        ready_list_pop(&kernel_obj.ready_lists[current->tcb.priority], current->tcb.priority);
        ready_list_push(&kernel_obj.ready_lists[current->tcb.priority],
                        current,
                        current->tcb.priority);
    }
    kernel_obj.current_thread = thread;

    /*执行上下文切换*/
    if (is_in_interrupt()) {
        context_switch_interrupt(current, thread);
    } else {
        context_switch(current, thread);
    }
    interrupt_enable(level);
}
