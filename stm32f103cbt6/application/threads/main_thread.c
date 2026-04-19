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

/*测试栈溢出检测,通过深递归触发*/
__attribute__((noinline)) static void test4(void)
{
    volatile uint8_t buf[64] = {0};

    buf[0] = 1;

    /*触发调度,检查栈溢出*/
    thread_yield();

    test4();
    
    /* 递归返回后仍有操作，防止尾递归优化 */
    buf[0] = 0;
}

/*测试信号量*/
static sem_t test5_sem;
static uint32_t test5_count = 0;

void test5_thread1(void *arg)
{
    (void)arg;
    while (1) {
        sem_take(&test5_sem, WAIT_FOREVER);
        test5_count++;
        kprintf("test5: thread1 got sem, count=%lu\r\n", test5_count);
    }
}

void test5_thread2(void *arg)
{
    (void)arg;
    while (1) {
        kprintf("test5: thread2 release sem\r\n");
        sem_release(&test5_sem);
    }
}

void test5(void)
{
    static thread_t t1, t2;
    static uint8_t stack1[512], stack2[512];

    sem_init(&test5_sem, 0);
    thread_init(&t1, "test5_t1", test5_thread1, NULL, 6, stack1, 512);
    thread_init(&t2, "test5_t2", test5_thread2, NULL, 5, stack2, 512);

    while (1) {
        thread_delay(2000);
        kprintf("test5: main running, count=%lu\r\n", test5_count);
    }
}

/*测试互斥锁优先级继承*/
static mutex_t test6_mutex;
static uint32_t test6_shared = 0;
static volatile uint32_t test6_low_cnt = 0;
static volatile uint32_t test6_mid_cnt = 0;
static volatile uint32_t test6_high_cnt = 0;

/* 忙等待延时，不阻塞线程，用于验证优先级继承 */
static void busy_delay(uint32_t ms)
{
    volatile uint32_t count = ms * 10000;
    while (count--) {
    }
}

/* 低优先级线程：先获取互斥锁，忙等待模拟持有锁 */
void test6_thread_low(void *arg)
{
    (void)arg;
    while (1) {
        mutex_take(&test6_mutex, WAIT_FOREVER);
        kprintf("test6: low locked\r\n");
        test6_low_cnt = 0;
        while (test6_low_cnt < 10) {
            kprintf("test6: low running\r\n");
            test6_low_cnt++;
            busy_delay(500);
        }
        kprintf("test6: low release\r\n");
        mutex_release(&test6_mutex);
        busy_delay(1000);
    }
}

/* 中优先级线程：不竞争锁，持续运行，用于验证是否被优先级继承后的低优先级线程阻塞 */
void test6_thread_mid(void *arg)
{
    (void)arg;
    test6_mid_cnt = 0;
    thread_delay(100);
    while (1) {
        kprintf("test6: mid running, cnt=%lu\r\n", test6_mid_cnt);
        test6_mid_cnt++;
        busy_delay(500);
    }
}

/* 高优先级线程：尝试获取互斥锁，触发优先级继承 */
void test6_thread_high(void *arg)
{
    (void)arg;
    thread_delay(200);
    while (1) {
        kprintf("test6: high try lock\r\n");
        mutex_take(&test6_mutex, WAIT_FOREVER);
        kprintf("test6: high locked\r\n");
        test6_high_cnt = 0;
        while (test6_high_cnt < 5) {
            kprintf("test6: high running\r\n");
            test6_high_cnt++;
            busy_delay(500);
        }
        kprintf("test6: high release\r\n");
        mutex_release(&test6_mutex);
        busy_delay(1000);
    }
}

void test6(void)
{
    static thread_t t_low, t_mid, t_high;
    static uint8_t stack_low[512], stack_mid[512], stack_high[512];

    mutex_init(&test6_mutex);
    /* 优先级：low=3 < mid=5 < high=7 */
    thread_init(&t_low, "test6_low", test6_thread_low, NULL, 3, stack_low, 512);
    thread_init(&t_mid, "test6_mid", test6_thread_mid, NULL, 5, stack_mid, 512);
    thread_init(&t_high, "test6_high", test6_thread_high, NULL, 7, stack_high, 512);

    while (1) {
        thread_delay(2000);
    }
}

/*测试消息队列*/
static mq_t test7_mq;
static uint8_t test7_pool[10 * sizeof(uint32_t)];

void test7_thread1(void *arg)
{
    (void)arg;
    uint32_t data = 0;
    while (1) {
        thread_delay(300);
        data++;
        kprintf("test7: thread1 send %lu\r\n", data);
        mq_send(&test7_mq, &data, WAIT_FOREVER);
    }
}

void test7_thread2(void *arg)
{
    (void)arg;
    uint32_t recv = 0;
    while (1) {
        mq_recv(&test7_mq, &recv, WAIT_FOREVER);
        kprintf("test7: thread2 recv %lu\r\n", recv);
    }
}

void test7(void)
{
    static thread_t t1, t2;
    static uint8_t stack1[512], stack2[512];

    mq_init(&test7_mq, test7_pool, sizeof(uint32_t), 10);
    thread_init(&t1, "test7_t1", test7_thread1, NULL, 5, stack1, 512);
    thread_init(&t2, "test7_t2", test7_thread2, NULL, 6, stack2, 512);

    while (1) {
        thread_delay(2000);
        kprintf("test7: main running\r\n");
    }
}

/*测试事件标志组*/
static event_t test8_event;

void test8_thread1(void *arg)
{
    (void)arg;
    while (1) {
        thread_delay(500);
        kprintf("test8: thread1 set event 0x01\r\n");
        event_set(&test8_event, 0x01);
        thread_delay(500);
        kprintf("test8: thread1 set event 0x02\r\n");
        event_set(&test8_event, 0x02);
    }
}

void test8_thread2(void *arg)
{
    (void)arg;
    uint32_t recved = 0;
    while (1) {
        event_wait(&test8_event, 0x03, 1, WAIT_FOREVER, &recved);
        kprintf("test8: thread2 got all events, flags=0x%lx\r\n", recved);
        event_clear(&test8_event, 0x03);
    }
}

void test8(void)
{
    static thread_t t1, t2;
    static uint8_t stack1[512], stack2[512];

    event_init(&test8_event);
    thread_init(&t1, "test8_t1", test8_thread1, NULL, 5, stack1, 512);
    thread_init(&t2, "test8_t2", test8_thread2, NULL, 6, stack2, 512);

    while (1) {
        thread_delay(2000);
        kprintf("test8: main running\r\n");
    }
}


void main(void *arg)
{
    (void)arg;
    test7();
    while(1) {
    }
}


/* 最后一个测试用例：使用外部中断（EXTI0）与线程同步，演示临界区嵌套（简易版，无互斥） */
static sem_t test9_sem;
static volatile uint32_t test9_shared = 0;

/* 使用文件中已有的 busy_delay 函数（重用，不重复定义） */

/* EXTI0 中断处理程序：进入/离开内核中断并释放信号量 */
void EXTI0_IRQHandler(void)
{
    irq_enter();

#ifdef HAL_MODULE_ENABLED
    if (__HAL_GPIO_EXTI_GET_IT(GPIO_PIN_0) != RESET) {
        __HAL_GPIO_EXTI_CLEAR_IT(GPIO_PIN_0);
    }
#endif

    sem_release(&test9_sem);
    kprintf("test9: EXTI0 IRQ released sem\r\n");

    irq_leave();
}

/* 初始化 PA0 为外部中断（上升沿触发） */
static void test9_exti_init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();

    GPIO_InitStruct.Pin = GPIO_PIN_0;
    GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    HAL_NVIC_SetPriority(EXTI0_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(EXTI0_IRQn);
}

/* 低优先级线程：嵌套临界区（通过关中断实现） */
void test9_thread_low(void *arg)
{
    (void)arg;
    while (1) {
        kprintf("test9: low work begin\r\n");

        /* 嵌套禁中断，模拟临界区嵌套 */
        uint8_t lvl1 = interrupt_disable();
        kprintf("test9: low in critical lvl1\r\n");
        uint8_t lvl2 = interrupt_disable();
        kprintf("test9: low in critical lvl2\r\n");

        /* 恢复一次嵌套级别（仍处于保护） */
        interrupt_enable(lvl2);
        kprintf("test9: low left nested level2\r\n");

    /* 此时如果外部中断触发，会唤醒高优先级线程 */
    busy_delay(50);

        /* 退出最外层临界区 */
        interrupt_enable(lvl1);
        kprintf("test9: low left critical lvl1\r\n");

        thread_delay(1000);
    }
}

/* 高优先级线程：等待 EXTI0 触发的信号量并在临界区内更新共享变量 */
void test9_thread_high(void *arg)
{
    (void)arg;
    while (1) {
        kprintf("test9: high waiting sem\r\n");
        sem_take(&test9_sem, WAIT_FOREVER);
        kprintf("test9: high got sem, enter critical\r\n");

        uint8_t lvl = interrupt_disable();
        test9_shared++;
        kprintf("test9: high incremented shared=%lu\r\n", test9_shared);
        interrupt_enable(lvl);
    }
}

void test9(void)
{
    static thread_t t_low, t_high;
    static uint8_t stack_low[512], stack_high[512];

    sem_init(&test9_sem, 0);
    test9_exti_init();

    /* 优先级：low=3, high=7 */
    thread_init(&t_low, "test9_low", test9_thread_low, NULL, 3, stack_low, 512);
    thread_init(&t_high, "test9_high", test9_thread_high, NULL, 7, stack_high, 512);

    while (1) {
        thread_delay(2000);
    }
}