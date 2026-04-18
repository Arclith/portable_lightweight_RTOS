#ifndef IPC_H
#define IPC_H

#include "def.h"

#ifdef __cplusplus
extern "C" {
#endif

void sem_init(sem_t *sem, int32_t initial_count);

int32_t sem_take(sem_t *sem, uint32_t timeout_ms);

int32_t sem_release(sem_t *sem);

void mutex_init(mutex_t *mutex);

int32_t mutex_take(mutex_t *mutex, uint32_t timeout_ms);

int32_t mutex_release(mutex_t *mutex);

int32_t mq_init(mq_t *mq, void *msg_pool, uint32_t msg_size, uint32_t max_msgs);

int32_t mq_send(mq_t *mq, const void *msg, uint32_t timeout_ms);

int32_t mq_recv(mq_t *mq, void *msg_buf, uint32_t timeout_ms);

int32_t mq_send_isr(mq_t *mq, const void *msg);

int32_t mq_recv_isr(mq_t *mq, void *msg_buf);

void event_init(event_t *event);

int32_t event_wait(event_t *event, uint32_t wait_flags, uint8_t mode, uint32_t timeout_ms, uint32_t *recved_flags);

int32_t event_set(event_t *event, uint32_t set_flags);

int32_t event_clear(event_t *event, uint32_t clear_flags);

#ifdef __cplusplus
}
#endif

#endif /* IPC_H */
