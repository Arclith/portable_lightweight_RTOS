#include "kernel.h"

#define IPC_OK      0
#define IPC_ERROR   (-1)
#define IPC_TIMEOUT (-2)
#define IPC_FULL    (-3)
#define IPC_EMPTY   (-4)

/**
 * @brief 初始化信号量。
 * @param sem 信号量对象指针。
 * @param initial_count 信号量初始计数值。
 */
void sem_init(sem_t *sem, int32_t initial_count)
{
    ASSERT(sem != NULL);

    /* 设置信号量初始计数 */
    sem->count = initial_count;

    /* 初始化等待线程链表 */
    list_init(&sem->wait_threads_list.head);
}

/**
 * @brief 获取信号量，若信号量不可用则阻塞等待。
 * @param sem 信号量对象指针。
 * @param timeout_ms 超时时间（毫秒），0 表示不等待直接返回。
 * @return IPC_OK 获取成功；IPC_ERROR 参数错误；IPC_TIMEOUT 超时。
 */
int32_t sem_take(sem_t *sem, uint32_t timeout_ms)
{
    thread_t *current;
    uint8_t level;

    ASSERT(sem != NULL);

    level = interrupt_disable();

    /* 信号量可用，直接获取 */
    if (sem->count > 0) {
        --sem->count;
        interrupt_enable(level);
        return IPC_OK;
    }

    /* 超时为 0，不等待直接返回 */
    if (timeout_ms == 0) {
        interrupt_enable(level);
        return IPC_TIMEOUT;
    }

    current = get_current_thread();
    ASSERT(current != NULL);

    /* 将当前线程加入等待链表 */
    list_push_back(&sem->wait_threads_list.head, &current->ipc_list);

    /* 设置线程状态为阻塞 */
    current->tcb.state = THREAD_BLOCKED;

    /* 设置唤醒时间 */
    current->tcb.wake_tick = get_tick() + timeout_ms;

    /* 从就绪队列移除 */
    ready_list_pop(&kernel_state.ready_lists[current->tcb.priority], current->tcb.priority);

    /* 加入等待线程管理链表 */
    wait_thread_insert(current);

    interrupt_enable(level);

    schedule();

    return IPC_OK;
}

/**
 * @brief 释放信号量，若有线程等待则唤醒一个。
 * @param sem 信号量对象指针。
 * @return IPC_OK 释放成功；IPC_ERROR 参数错误。
 */
int32_t sem_release(sem_t *sem)
{
    thread_t *thread;
    list_t *node;
    uint8_t level;

    ASSERT(sem != NULL);

    level = interrupt_disable();

    /* 有线程等待，唤醒一个 */
    if (!list_is_empty(&sem->wait_threads_list.head)) {
        /* 从等待链表取出 */
        node = list_pop_front(&sem->wait_threads_list.head);
        thread = CONTAINER_OF(node, thread_t, ipc_list);
        list_remove(&thread->ipc_list);

        /* 设置线程状态为就绪 */
        thread->tcb.state = THREAD_READY;

        /* 加入就绪队列 */
        ready_list_push(&kernel_state.ready_lists[thread->tcb.priority], thread, thread->tcb.priority);
        interrupt_enable(level);

        schedule();
        return IPC_OK;
    }

    /* 无线程等待，增加信号量计数 */
    ++sem->count;
    interrupt_enable(level);
    return IPC_OK;
}

/**
 * @brief 初始化互斥锁。
 * @param mutex 互斥锁对象指针。
 */
void mutex_init(mutex_t *mutex)
{
    ASSERT(mutex != NULL);

    /* 初始为未锁定状态 */
    mutex->hold = 1;
    mutex->owner = NULL;
    mutex->original_priority = 0;

    /* 初始化等待线程链表 */
    list_init(&mutex->wait_threads_list.head);
}

/**
 * @brief 获取互斥锁，支持优先级继承，若不可用则阻塞等待。
 * @param mutex 互斥锁对象指针。
 * @param timeout_ms 超时时间（毫秒），0 表示不等待直接返回。
 * @return IPC_OK 获取成功；IPC_ERROR 参数错误；IPC_TIMEOUT 超时。
 */
int32_t mutex_take(mutex_t *mutex, uint32_t timeout_ms)
{
    thread_t *current = get_current_thread();
    uint8_t level;

    ASSERT(mutex != NULL);
    ASSERT(current != NULL);

    level = interrupt_disable();

    /* 互斥锁未锁定，获取成功 */
    if (mutex->hold == 1) {
        mutex->hold = 0;
        mutex->owner = current;
        mutex->original_priority = mutex->owner->tcb.priority;
        interrupt_enable(level);
        return IPC_OK;
    }

    /* 当前线程已持有锁，允许重入 */
    if (mutex->owner == current) {
        interrupt_enable(level);
        return IPC_OK;
    }

    /* 优先级继承：提升持有者优先级 */
    if (current->tcb.priority > mutex->owner->tcb.priority) {
        mutex->owner->tcb.priority = current->tcb.priority; 
    }

    /* 超时为 0，不等待直接返回 */
    if (timeout_ms == 0) {
        interrupt_enable(level);
        return IPC_TIMEOUT;
    }

    /* 将当前线程加入等待链表 */
    list_push_back(&mutex->wait_threads_list.head, &current->ipc_list);

    /* 设置线程状态为阻塞 */
    current->tcb.state = THREAD_BLOCKED;

    /* 设置唤醒时间 */
    current->tcb.wake_tick = get_tick() + timeout_ms;

    /* 从就绪队列移除 */
    ready_list_pop(&kernel_state.ready_lists[current->tcb.priority], current->tcb.priority);

    /* 加入等待线程管理链表 */
    wait_thread_insert(current);

    interrupt_enable(level);

    schedule();

    return IPC_OK;
}

/**
 * @brief 释放互斥锁，若有线程等待则转移所有权。
 * @param mutex 互斥锁对象指针。
 * @return IPC_OK 释放成功；IPC_ERROR 参数错误或非持有者调用。
 */
int32_t mutex_release(mutex_t *mutex)
{
    thread_t *thread;
    list_t *node;
    uint8_t level;

    ASSERT(mutex != NULL);
    ASSERT(mutex->owner != NULL);
    ASSERT(mutex->owner == get_current_thread());

    level = interrupt_disable();

    /* 恢复持有者原始优先级 */
    mutex->owner->tcb.priority = mutex->original_priority;

    /* 有线程等待，转移所有权 */
    if (!list_is_empty(&mutex->wait_threads_list.head)) {
        /* 从等待链表取出 */
        node = list_pop_front(&mutex->wait_threads_list.head);
        thread = CONTAINER_OF(node, thread_t, ipc_list);
        list_remove(&thread->ipc_list);

        /* 设置线程状态为就绪 */
        thread->tcb.state = THREAD_READY;

        /* 加入就绪队列 */
        ready_list_push(&kernel_state.ready_lists[thread->tcb.priority], thread, thread->tcb.priority);

        /* 转移锁所有权 */
        mutex->owner = thread;
        mutex->original_priority = thread->tcb.priority;
        interrupt_enable(level);

        schedule();
        return IPC_OK;
    }

    /* 无线程等待，释放锁 */
    mutex->hold = 1;
    mutex->owner = NULL;
    mutex->original_priority = 0;
    interrupt_enable(level);
    return IPC_OK;
}

/**
 * @brief 初始化消息队列。
 * @param mq 消息队列对象指针。
 * @param msg_pool 消息池内存地址，由调用者分配。
 * @param msg_size 单条消息大小（字节）。
 * @param max_msgs 消息池可容纳的最大消息数量。
 * @return IPC_OK 初始化成功；IPC_ERROR 参数错误。
 */
int32_t mq_init(mq_t *mq, void *msg_pool, uint32_t msg_size, uint32_t max_msgs)
{
    ASSERT(mq != NULL);
    ASSERT(msg_pool != NULL);
    ASSERT(msg_size > 0);
    ASSERT(max_msgs > 0);

    mq->msg_pool = msg_pool;
    mq->msg_size = msg_size;
    mq->max_msgs = max_msgs;
    mq->used = 0;
    mq->in_index = 0;
    mq->out_index = 0;

    /* 初始化等待发送和接收链表 */
    list_init(&mq->wait_send_list.head);
    list_init(&mq->wait_recv_list.head);

    return IPC_OK;
}

/**
 * @brief 发送消息到队列，若队列满则阻塞等待。
 * @param mq 消息队列对象指针。
 * @param msg 待发送消息的数据指针。
 * @param timeout_ms 超时时间（毫秒），0 表示不等待直接返回。
 * @return IPC_OK 发送成功；IPC_ERROR 参数错误；IPC_FULL 队列满且超时为 0。
 */
int32_t mq_send(mq_t *mq, const void *msg, uint32_t timeout_ms)
{
    uint8_t *dst;
    uint32_t i;
    thread_t *current;
    uint8_t level;

    ASSERT(mq != NULL);
    ASSERT(msg != NULL);

    level = interrupt_disable();

    /* 队列未满，写入消息 */
    if (mq->used < mq->max_msgs) {
        /* 计算写入位置并拷贝数据 */
        dst = (uint8_t *)mq->msg_pool + (mq->in_index * mq->msg_size);
        for (i = 0; i < mq->msg_size; ++i) {
            dst[i] = ((const uint8_t *)msg)[i];
        }

        /* 更新入队索引和已用数量 */
        mq->in_index = (mq->in_index + 1) % mq->max_msgs;
        ++mq->used;

        /* 有线程等待接收，唤醒一个 */
        if (!list_is_empty(&mq->wait_recv_list.head)) {
            list_t *node = list_pop_front(&mq->wait_recv_list.head);
            current = CONTAINER_OF(node, thread_t, ipc_list);
            list_remove(&current->ipc_list);
            current->tcb.state = THREAD_READY;
            ready_list_push(&kernel_state.ready_lists[current->tcb.priority], current, current->tcb.priority);
            interrupt_enable(level);
            schedule();
        } else {
            interrupt_enable(level);
        }
        return IPC_OK;
    }

    /* 超时为 0，不等待直接返回 */
    if (timeout_ms == 0) {
        interrupt_enable(level);
        return IPC_FULL;
    }

    current = get_current_thread();
    ASSERT(current != NULL);

    /* 将当前线程加入等待发送链表 */
    list_push_back(&mq->wait_send_list.head, &current->ipc_list);

    /* 设置线程状态为阻塞 */
    current->tcb.state = THREAD_BLOCKED;

    /* 设置唤醒时间 */
    current->tcb.wake_tick = get_tick() + timeout_ms;

    /* 从就绪队列移除 */
    ready_list_pop(&kernel_state.ready_lists[current->tcb.priority], current->tcb.priority);

    /* 加入等待线程管理链表 */
    wait_thread_insert(current);

    interrupt_enable(level);

    schedule();

    return IPC_OK;
}

/**
 * @brief 从队列接收消息，若队列空则阻塞等待。
 * @param mq 消息队列对象指针。
 * @param msg_buf 接收消息的缓冲区指针。
 * @param timeout_ms 超时时间（毫秒），0 表示不等待直接返回。
 * @return IPC_OK 接收成功；IPC_ERROR 参数错误；IPC_EMPTY 队列空且超时为 0。
 */
int32_t mq_recv(mq_t *mq, void *msg_buf, uint32_t timeout_ms)
{
    const uint8_t *src;
    uint32_t i;
    thread_t *current;
    uint8_t level;

    ASSERT(mq != NULL);
    ASSERT(msg_buf != NULL);

    level = interrupt_disable();

    /* 队列有消息，读取消息 */
    if (mq->used > 0) {
        /* 计算读取位置并拷贝数据 */
        src = (const uint8_t *)mq->msg_pool + (mq->out_index * mq->msg_size);
        for (i = 0; i < mq->msg_size; ++i) {
            ((uint8_t *)msg_buf)[i] = src[i];
        }

        /* 更新出队索引和已用数量 */
        mq->out_index = (mq->out_index + 1) % mq->max_msgs;
        --mq->used;

        /* 有线程等待发送，唤醒一个 */
        if (!list_is_empty(&mq->wait_send_list.head)) {
            list_t *node = list_pop_front(&mq->wait_send_list.head);
            current = CONTAINER_OF(node, thread_t, ipc_list);
            list_remove(&current->ipc_list);
            current->tcb.state = THREAD_READY;
            ready_list_push(&kernel_state.ready_lists[current->tcb.priority], current, current->tcb.priority);
            interrupt_enable(level);
            schedule();
        } else {
            interrupt_enable(level);
        }
        return IPC_OK;
    }

    /* 超时为 0，不等待直接返回 */
    if (timeout_ms == 0) {
        interrupt_enable(level);
        return IPC_EMPTY;
    }

    current = get_current_thread();
    ASSERT(current != NULL);

    /* 将当前线程加入等待接收链表 */
    list_push_back(&mq->wait_recv_list.head, &current->ipc_list);

    /* 设置线程状态为阻塞 */
    current->tcb.state = THREAD_BLOCKED;

    /* 设置唤醒时间 */
    current->tcb.wake_tick = get_tick() + timeout_ms;

    /* 从就绪队列移除 */
    ready_list_pop(&kernel_state.ready_lists[current->tcb.priority], current->tcb.priority);

    /* 加入等待线程管理链表 */
    wait_thread_insert(current);

    interrupt_enable(level);

    schedule();

    return IPC_OK;
}

/**
 * @brief 中断服务例程中发送消息（非阻塞）。
 * @param mq 消息队列对象指针。
 * @param msg 待发送消息的数据指针。
 * @return IPC_OK 发送成功；IPC_ERROR 参数错误；IPC_FULL 队列满。
 */
int32_t mq_send_isr(mq_t *mq, const void *msg)
{
    uint8_t *dst;
    uint32_t i;
    uint8_t level;

    ASSERT(mq != NULL);
    ASSERT(msg != NULL);

    level = interrupt_disable();

    /* 队列满，返回错误 */
    if (mq->used >= mq->max_msgs) {
        interrupt_enable(level);
        return IPC_FULL;
    }

    /* 计算写入位置并拷贝数据 */
    dst = (uint8_t *)mq->msg_pool + (mq->in_index * mq->msg_size);
    for (i = 0; i < mq->msg_size; ++i) {
        dst[i] = ((const uint8_t *)msg)[i];
    }

    /* 更新入队索引和已用数量 */
    mq->in_index = (mq->in_index + 1) % mq->max_msgs;
    ++mq->used;

    interrupt_enable(level);
    return IPC_OK;
}

/**
 * @brief 中断服务例程中接收消息（非阻塞）。
 * @param mq 消息队列对象指针。
 * @param msg_buf 接收消息的缓冲区指针。
 * @return IPC_OK 接收成功；IPC_ERROR 参数错误；IPC_EMPTY 队列空。
 */
int32_t mq_recv_isr(mq_t *mq, void *msg_buf)
{
    const uint8_t *src;
    uint32_t i;
    uint8_t level;

    ASSERT(mq != NULL);
    ASSERT(msg_buf != NULL);

    level = interrupt_disable();

    /* 队列空，返回错误 */
    if (mq->used == 0) {
        interrupt_enable(level);
        return IPC_EMPTY;
    }

    /* 计算读取位置并拷贝数据 */
    src = (const uint8_t *)mq->msg_pool + (mq->out_index * mq->msg_size);
    for (i = 0; i < mq->msg_size; ++i) {
        ((uint8_t *)msg_buf)[i] = src[i];
    }

    /* 更新出队索引和已用数量 */
    mq->out_index = (mq->out_index + 1) % mq->max_msgs;
    --mq->used;

    interrupt_enable(level);
    return IPC_OK;
}

/**
 * @brief 初始化事件标志组。
 * @param event 事件对象指针。
 */
void event_init(event_t *event)
{
    ASSERT(event != NULL);

    /* 清除所有事件标志 */
    event->flags = 0;

    /* 初始化等待线程链表 */
    list_init(&event->wait_threads_list.head);
}

/**
 * @brief 等待事件标志，支持任意标志位满足或所有标志位满足两种模式。
 * @param event 事件对象指针。
 * @param wait_flags 等待的事件标志位掩码。
 * @param mode 等待模式，0 表示任意一位满足即可，1 表示所有位都需满足。
 * @param timeout_ms 超时时间（毫秒），0 表示不等待直接返回。
 * @param recved_flags 输出参数，返回匹配时的实际标志值，可为 NULL。
 * @return IPC_OK 等待成功；IPC_ERROR 参数错误；IPC_TIMEOUT 超时。
 */
int32_t event_wait(event_t *event, uint32_t wait_flags, uint8_t mode, uint32_t timeout_ms, uint32_t *recved_flags)
{
    thread_t *current;
    uint32_t matched;
    uint8_t level;

    ASSERT(event != NULL);
    ASSERT(wait_flags != 0);

    level = interrupt_disable();

    /* 检查事件是否满足 */
    if (mode == 0) {
        /* 任意一位满足即可 */
        matched = event->flags & wait_flags;
    } else {
        /* 所有位都需满足 */
        matched = ((event->flags & wait_flags) == wait_flags) ? wait_flags : 0;
    }

    /* 事件已满足，直接返回 */
    if (matched) {
        if (recved_flags != NULL) {
            *recved_flags = event->flags;
        }
        interrupt_enable(level);
        return IPC_OK;
    }

    /* 超时为 0，不等待直接返回 */
    if (timeout_ms == 0) {
        interrupt_enable(level);
        return IPC_TIMEOUT;
    }

    current = get_current_thread();
    ASSERT(current != NULL);

    /* 保存等待参数到 TCB */
    current->tcb.event_flags = wait_flags;
    current->tcb.event_mode = mode;
    current->tcb.ipc_msg_buf = (void *)recved_flags;

    /* 将当前线程加入等待链表 */
    list_push_back(&event->wait_threads_list.head, &current->ipc_list);

    /* 设置线程状态为阻塞 */
    current->tcb.state = THREAD_BLOCKED;

    /* 设置唤醒时间 */
    current->tcb.wake_tick = get_tick() + timeout_ms;

    /* 从就绪队列移除 */
    ready_list_pop(&kernel_state.ready_lists[current->tcb.priority], current->tcb.priority);

    /* 加入等待线程管理链表 */
    wait_thread_insert(current);

    interrupt_enable(level);

    schedule();

    return IPC_OK;
}

/**
 * @brief 设置事件标志位，并唤醒满足条件的等待线程。
 * @param event 事件对象指针。
 * @param set_flags 要设置的事件标志位掩码。
 * @return IPC_OK 设置成功；IPC_ERROR 参数错误。
 */
int32_t event_set(event_t *event, uint32_t set_flags)
{
    thread_t *thread;
    list_t *node;
    list_t *tmp;
    uint32_t matched;
    uint32_t *recved_flags;
    uint8_t level;
    bool need_schedule = false;

    ASSERT(event != NULL);

    level = interrupt_disable();

    /* 设置事件标志位 */
    event->flags |= set_flags;

    /* 遍历等待链表，唤醒满足条件的线程 */
    LIST_FOR_EACH_SAFE(node, tmp, &event->wait_threads_list.head) {
        thread = CONTAINER_OF(node, thread_t, ipc_list);

        /* 根据模式检查是否满足 */
        if (thread->tcb.event_mode == 0) {
            matched = event->flags & thread->tcb.event_flags;
        } else {
            matched = ((event->flags & thread->tcb.event_flags) == thread->tcb.event_flags) ? thread->tcb.event_flags : 0;
        }
        if (matched) {
            /* 返回实际标志值 */
            recved_flags = (uint32_t *)thread->tcb.ipc_msg_buf;
            if (recved_flags != NULL) {
                *recved_flags = event->flags;
            }

            /* 从等待链表移除 */
            list_remove(node);

            /* 设置线程状态为就绪 */
            thread->tcb.state = THREAD_READY;

            /* 加入就绪队列 */
            ready_list_push(&kernel_state.ready_lists[thread->tcb.priority], thread, thread->tcb.priority);
            need_schedule = true;
        }
    }

    interrupt_enable(level);

    if (need_schedule) {
        schedule();
    }

    return IPC_OK;
}

/**
 * @brief 清除事件标志位。
 * @param event 事件对象指针。
 * @param clear_flags 要清除的事件标志位掩码。
 * @return IPC_OK 清除成功；IPC_ERROR 参数错误。
 */
int32_t event_clear(event_t *event, uint32_t clear_flags)
{
    ASSERT(event != NULL);

    /* 清除指定的事件标志位 */
    event->flags &= ~clear_flags;
    return IPC_OK;
}
