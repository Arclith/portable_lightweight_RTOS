#include "kernel.h"

/**
 * @brief 初始化信号量计数值。
 * @param sem 信号量对象。
 * @param initial_count 初始计数。
 */
void semaphore_init(semaphore_t *sem, int32_t initial_count)
{
    if (sem == NULL) {
        return;
    }
    sem->count = initial_count;
}

/**
 * @brief 尝试获取一次信号量（非阻塞）。
 * @param sem 信号量对象。
 * @return true 获取成功；false 获取失败。
 */
bool semaphore_try_take(semaphore_t *sem)
{
    if (sem == NULL) {
        return false;
    }

    if (sem->count <= 0) {
        return false;
    }

    --sem->count;
    return true;
}

/**
 * @brief 释放一次信号量。
 * @param sem 信号量对象。
 */
void semaphore_give(semaphore_t *sem)
{
    if (sem == NULL) {
        return;
    }
    ++sem->count;
}
