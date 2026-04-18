#ifndef DEF_H
#define DEF_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "config.h"

typedef struct list {
    struct list *next; /* 指向下一个链表节点（环形链表） */
    struct list *prev; /* 指向上一个链表节点（环形链表） */
} list_t;

#define LIST_FOR_EACH(pos, head) \
    for ((pos) = (head)->next; (pos) != (head); (pos) = (pos)->next)

#define LIST_FOR_EACH_SAFE(pos, tmp, head) \
    for ((pos) = (head)->next, (tmp) = (pos)->next; (pos) != (head); \
         (pos) = (tmp), (tmp) = (pos)->next)

typedef enum {
    THREAD_READY = 0,   /* 就绪态：可被调度运行 */
    THREAD_RUNNING,     /* 运行态：当前正在运行的线程 */
    THREAD_BLOCKED,     /* 阻塞态：等待事件/信号/延时 */
    THREAD_SUSPENDED    /* 挂起态：被显式挂起，不参与调度 */
} thread_state_t;

#define WAIT_FOREVER 0xFFFFFFFFU /* 等待永远（用于阻塞接口） */

/* 线程入口函数类型：参数为 void*，无返回值 */
typedef void (*thread_entry_t)(void *arg);

typedef struct tcb {
    const char *name;         /* 线程名称（仅保存指针） */
    thread_entry_t entry;     /* 线程入口函数 */
    void *arg;                /* 传递给线程入口的参数 */
    uint8_t priority;         /* 线程优先级（0..CONFIG_MAX_PRIORITIES-1） */

    void *sp;                 /* 当前保存的栈指针（用于上下文切换） */
    void *stack_addr;         /* 线程栈缓冲区起始地址（栈向下增长） */
    uint32_t stack_size;      /* 线程栈缓冲区大小（字节） */

    thread_state_t state;     /* 线程当前状态 */
    uint32_t wake_tick;       /* 用于延时/唤醒的节拍值 */
    uint32_t event_flags;     /* 线程等待/接收的事件标志位 */
    uint8_t event_mode;       /* 事件等待模式（例如 OR/AND/清除行为） */
    void *ipc_msg_buf;        /* IPC/消息缓冲区指针（如消息队列使用） */
} tcb_t;

typedef struct kernel_thread {
    list_t list;       /* 用于把线程链接到就绪/等待队列的节点 */
    list_t ipc_list;   /* 用于 IPC（消息/事件）等待队列的节点 */
    tcb_t tcb;         /* 线程控制块（实际线程元数据） */
} thread_t;

typedef struct {
    list_t head; /* 链表头节点（用于保存线程列表） */
} thread_list_t;

typedef thread_list_t ready_list_t;

typedef struct {
    int32_t count;                 /* 信号量计数 */
    thread_list_t wait_threads_list; /* 等待此信号量的线程链表 */
} sem_t;

typedef struct {
    int32_t hold;                  /* 递归锁持有计数（或是否被持有） */
    thread_t *owner;               /* 当前占有该互斥量的线程（NULL 表示未被占用） */
    uint8_t original_priority;     /* 占用时记录的原始优先级（用于优先级继承） */
    thread_list_t wait_threads_list; /* 等待获取互斥量的线程链表 */
} mutex_t;

typedef struct {
    void *msg_pool;                /* 指向消息缓冲区内存的指针 */
    uint32_t msg_size;             /* 单条消息的大小（字节） */
    uint32_t max_msgs;             /* 环形队列能容纳的最大消息数 */
    uint32_t used;                 /* 当前已使用的消息数 */
    uint32_t in_index;             /* 写入索引（下一个消息写入位置） */
    uint32_t out_index;            /* 读取索引（下一个消息读取位置） */
    thread_list_t wait_send_list;  /* 等待发送（当缓冲区满时）的线程链表 */
    thread_list_t wait_recv_list;  /* 等待接收（当缓冲区空时）的线程链表 */
} mq_t;

typedef struct {
    uint32_t flags;                /* 事件标志位集合（用户定义的事件位） */
    thread_list_t wait_threads_list; /* 等待事件的线程链表 */
} event_t;

typedef struct {
    ready_list_t ready_lists[CONFIG_MAX_PRIORITIES]; /* 各优先级的就绪队列数组 */
    thread_list_t wait_threads_list; /* 全局等待线程链表（例如延时队列） */
    thread_t *current_thread;       /* 当前运行的线程指针 */
    uint32_t ready_bitmap;          /* 优先级位图，用于快速查找最高就绪优先级 */
    uint32_t tick_counter;          /* 系统节拍计数器 */
    uint32_t thread_counter;        /* 当前已创建的线程数量 */
    uint32_t irq_nesting;           /* 中断嵌套计数 */
    bool in_interrupt;              /* 标记当前是否在中断上下文 */
    bool kernel_started;            /* 标记调度器/内核是否已启动 */
} kernel_state_t;

extern kernel_state_t kernel_state;


#define CONTAINER_OF(ptr, type, member) \
    ((type *)((char *)(ptr) - offsetof(type, member))) /* 从成员指针获取包含该成员的结构体指针 */

/**
 * @brief 将链表节点初始化为自环。
 * @param node 待初始化节点。
 */
static inline void list_node_init(list_t *node)
{
    node->next = node;
    node->prev = node;
}

/**
 * @brief 初始化链表头。
 * @param head 链表头。
 */
static inline void list_init(list_t *head)
{
    list_node_init(head);
}

/**
 * @brief 判断链表是否为空。
 * @param head 链表头。
 * @return true 为空；false 非空。
 */
static inline bool list_is_empty(const list_t *head)
{
    return head->next == head;
}

/**
 * @brief 在两个节点之间插入节点。
 * @param prev 前驱节点。
 * @param next 后继节点。
 * @param node 待插入节点。
 */
static inline void list_insert_between(list_t *prev, list_t *next, list_t *node)
{
    node->next = next;
    node->prev = prev;
    prev->next = node;
    next->prev = node;
}

/**
 * @brief 头插节点。
 * @param head 链表头。
 * @param node 待插入节点。
 */
static inline void list_push_front(list_t *head, list_t *node)
{
    list_insert_between(head, head->next, node);
}

/**
 * @brief 尾插节点。
 * @param head 链表头。
 * @param node 待插入节点。
 */
static inline void list_push_back(list_t *head, list_t *node)
{
    list_insert_between(head->prev, head, node);
}

/**
 * @brief 从链表中移除节点。
 * @param node 待移除节点。
 */
static inline void list_remove(list_t *node)
{
    node->prev->next = node->next;
    node->next->prev = node->prev;
    list_node_init(node);
}

/**
 * @brief 获取首节点。
 * @param head 链表头。
 * @return 首节点；若空则返回 NULL。
 */
static inline list_t *list_front(list_t *head)
{
    return list_is_empty(head) ? NULL : head->next;
}

/**
 * @brief 获取尾节点。
 * @param head 链表头。
 * @return 尾节点；若空则返回 NULL。
 */
static inline list_t *list_back(list_t *head)
{
    return list_is_empty(head) ? NULL : head->prev;
}

/**
 * @brief 弹出首节点。
 * @param head 链表头。
 * @return 弹出的节点；若空则返回 NULL。
 */
static inline list_t *list_pop_front(list_t *head)
{
    list_t *node = list_front(head);
    if (node != NULL) {
        list_remove(node);
    }
    return node;
}

/**
 * @brief 弹出尾节点。
 * @param head 链表头。
 * @return 弹出的节点；若空则返回 NULL。
 */
static inline list_t *list_pop_back(list_t *head)
{
    list_t *node = list_back(head);
    if (node != NULL) {
        list_remove(node);
    }
    return node;
}

#endif /* DEF_H */
