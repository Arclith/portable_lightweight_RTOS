#include "kernel.h"
#include "stm32f1xx_hal.h"
#include "LED.h"

/*测试delay和等待队列,systick*/
void test1(void)
{
    LED_Handle_t led = {
        .GPIO_pin = GPIO_PIN_9,
        .GPIOx = GPIOB,
        .LED_STATE = LED_ON
    };
    LED_Init(&led);
    LED_SetState(&led, LED_ON);
    kprintf("Hello, World!\n");
    while (1) {
        thread_delay(1000);
        LED_Toggle(&led);
    }
}

/*测试发生fault异常信息打印*/
__attribute__((noinline)) void test2(void)
{
    SCB->CCR |= SCB_CCR_DIV_0_TRP_Msk;
    
    volatile int a = 1;
    volatile int b = 0;
    volatile int c = a / b;
    (void)c;
}

/*测试assert*/
void test3(void)
{
    volatile int a = 1;
    ASSERT(a == 0);
}

void main(void *arg)
{
    (void)arg;
    test3();
    while(1) {
    }
}