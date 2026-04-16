#include "kernel.h"
#include "stm32f1xx_hal.h"
#include "LED.h"

void main(void *arg)
{
    (void)arg;
    LED_Handle_t led = {
        .GPIO_pin = GPIO_PIN_9,
        .GPIOx = GPIOB,
        .LED_STATE = LED_ON
    };
    LED_Init(&led);
    LED_SetState(&led, LED_ON);
    while (1) {
        thread_delay(500);
        LED_Toggle(&led);
    }
}