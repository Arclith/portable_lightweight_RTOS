#ifndef DEF_H
#define DEF_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "config.h"

typedef struct list {
    struct list *next;
    struct list *prev;
} list_t;

#define LIST_FOR_EACH(pos, head) \
    for ((pos) = (head)->next; (pos) != (head); (pos) = (pos)->next)

#define LIST_FOR_EACH_SAFE(pos, tmp, head) \
    for ((pos) = (head)->next, (tmp) = (pos)->next; (pos) != (head); \
         (pos) = (tmp), (tmp) = (pos)->next)

typedef enum {
    THREAD_READY = 0,
    THREAD_RUNNING,
    THREAD_BLOCKED,
    THREAD_SUSPENDED
} thread_state_t;

#define WAIT_FOREVER 0xFFFFFFFFU

typedef void (*thread_entry_t)(void *arg);

typedef struct tcb {
    const char *name;
    thread_entry_t entry;
    void *arg;
    uint8_t priority;

    void *sp;              
    void *stack_addr;       
    uint32_t stack_size;   

    thread_state_t state;
    uint32_t wake_tick;
} tcb_t;

typedef struct kernel_thread {
    list_t list;
    tcb_t tcb;
} thread_t;

typedef struct {
    int32_t count;
} semaphore_t;

typedef struct {
    list_t head;
} thread_list_t;

typedef thread_list_t ready_list_t;

typedef struct {
    ready_list_t ready_lists[CONFIG_MAX_PRIORITIES];
    thread_list_t wait_threads_list;
    thread_t *current_thread;
    uint32_t ready_bitmap;
    uint32_t tick_counter;
    uint32_t thread_counter;
    uint32_t irq_nesting;
    bool in_interrupt;
    bool kernel_started;
} kernel_state_t;

extern kernel_state_t kernel_state;


#define CONTAINER_OF(ptr, type, member) \
    ((type *)((char *)(ptr) - offsetof(type, member)))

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
