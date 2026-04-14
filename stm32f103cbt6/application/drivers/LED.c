//默认外部下拉,高电平有效
#include "led.h"
#include "stm32f103xb.h"
#include "stm32f1xx_hal.h"
#include "stm32f1xx_hal_gpio.h"



//led初始化
void LED_Init(LED_Handle_t *led){

    //开启时钟
    if (led->GPIOx == GPIOA) __HAL_RCC_GPIOA_CLK_ENABLE();
    else if (led->GPIOx == GPIOB) __HAL_RCC_GPIOB_CLK_ENABLE();
    else if (led->GPIOx == GPIOC) __HAL_RCC_GPIOC_CLK_ENABLE();

    //初始化gpio
    GPIO_InitTypeDef GPIO_InitStruct={0};
    GPIO_InitStruct.Mode=GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pin=led->GPIO_pin;
    GPIO_InitStruct.Pull=GPIO_NOPULL;
    GPIO_InitStruct.Speed=GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(led->GPIOx,&GPIO_InitStruct);

    //led默认为灭
    HAL_GPIO_WritePin(led->GPIOx, led->GPIO_pin,GPIO_PIN_SET);
}

//led状态设置
void LED_SetState(LED_Handle_t *led,LED_STATE_t LED_state){
    HAL_GPIO_WritePin(led->GPIOx, led->GPIO_pin,(GPIO_PinState)LED_state);
}

//led状态读取
LED_STATE_t LED_ReadState(LED_Handle_t *led){
    LED_STATE_t LED_state=(LED_STATE_t)HAL_GPIO_ReadPin(led->GPIOx, led->GPIO_pin);
    return LED_state;
}

//led状态翻转
void LED_Toggle(LED_Handle_t *led){
    LED_STATE_t LED_state=LED_ReadState(led);
    HAL_GPIO_WritePin(led->GPIOx, led->GPIO_pin,(GPIO_PinState)(!LED_state));
}
