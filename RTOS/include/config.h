#ifndef CONFIG_H
#define CONFIG_H


#define DEBUG

/* 最大线程数量 */
#define CONFIG_MAX_THREADS 16u

/* 优先级数量([0, CONFIG_MAX_PRIORITIES - 1]) ,优先级越高数值越大 */
#define CONFIG_MAX_PRIORITIES 8u

/* 系统节拍频率（Hz） */
#define CONFIG_TICK_HZ 1000u

/* 是否启用软件定时器*/
//#define CONFIG_SOFT_TIMERS

/* 定义后启用 CLZ 路径获取最高优先级 */
//#define CONFIG_READY_BITMAP_USE_CLZ

#define MAIN_THREAD_STACK_SIZE 1024u

#endif /* CONFIG_H */

