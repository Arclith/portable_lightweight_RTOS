#ifndef __LED_H__
#define __LED_H__

#include "stm32f1xx_hal.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum{
    LED_ON = 1,
    LED_OFF = 0
}LED_STATE_t;

typedef struct {
    uint16_t GPIO_pin;//led引脚
    LED_STATE_t LED_STATE;//led状态
    GPIO_TypeDef *GPIOx;//led端口
}LED_Handle_t;

void LED_Init(LED_Handle_t *led);
void LED_SetState(LED_Handle_t *led,LED_STATE_t LED_state);
LED_STATE_t LED_ReadState(LED_Handle_t *led);
void LED_Toggle(LED_Handle_t *led);


#ifdef __cplusplus
}
#endif

#endif /* __LED_H__ */
