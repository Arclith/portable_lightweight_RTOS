#ifndef TIMER_H
#define TIMER_H

#include "def.h"

#ifdef __cplusplus
extern "C" {
#endif




/**
 * @brief 处理系统 tick：推进时间、唤醒线程并触发调度。
 */
void systick_handler(void);


/**
 * @brief 将线程插入延时等待队列。
 * @param thread 线程对象。
 */
void wait_thread_insert(thread_t *thread);

/**
 * @brief 扫描等待队列并唤醒到期线程。
 */
void wait_thread_wake(void);



#ifdef __cplusplus
}
#endif

#endif /* TIMER_H */
