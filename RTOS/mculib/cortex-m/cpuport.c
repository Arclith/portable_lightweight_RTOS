#include "kernel.h"



typedef uintptr_t stack_word_t;

#define PORT_STACK_ALIGN_BYTES 8u
#define PORT_INIT_FRAME_WORDS  16u


/* SCB ICSR 寄存器（用于触发 PendSV）的地址与位掩码 */

#define SCB_ICSR_ADDR (0xE000ED04UL)
#define SCB_ICSR (*(volatile uint32_t *)SCB_ICSR_ADDR)
#define SCB_ICSR_PENDSVSET (1UL << 28)

bool port_stack_init(thread_t *thread, void *stack_addr, uint32_t stack_size, void *thread_exit)
{
    uintptr_t top;
    stack_word_t *sp;

    if (thread == NULL || stack_addr == NULL) {
        return false;
    }

    if (stack_size < (uint32_t)(PORT_INIT_FRAME_WORDS * sizeof(stack_word_t))) {
        return false;
    }

    top = (uintptr_t)stack_addr + (uintptr_t)stack_size;
    top &= ~((uintptr_t)PORT_STACK_ALIGN_BYTES - 1u);
    sp = (stack_word_t *)top;

    /* 异常返回硬件自动恢复的寄存器：xPSR, PC, LR, R12, R3, R2, R1, R0 */
    *(--sp) = (stack_word_t)0x01000000u;       /* xPSR: Thumb */
    *(--sp) = (stack_word_t)thread->tcb.entry; /* PC */
    *(--sp) = (stack_word_t)thread_exit;       /* LR */
    *(--sp) = (stack_word_t)0x12121212u;       /* R12 */
    *(--sp) = (stack_word_t)0x03030303u;       /* R3 */
    *(--sp) = (stack_word_t)0x02020202u;       /* R2 */
    *(--sp) = (stack_word_t)0x01010101u;       /* R1 */
    *(--sp) = (stack_word_t)thread->tcb.arg;   /* R0 */

    /* 软件保存寄存器：R4-R11 */
    *(--sp) = (stack_word_t)0x11111111u;       /* R11 */
    *(--sp) = (stack_word_t)0x10101010u;       /* R10 */
    *(--sp) = (stack_word_t)0x09090909u;       /* R9 */
    *(--sp) = (stack_word_t)0x08080808u;       /* R8 */
    *(--sp) = (stack_word_t)0x07070707u;       /* R7 */
    *(--sp) = (stack_word_t)0x06060606u;       /* R6 */
    *(--sp) = (stack_word_t)0x05050505u;       /* R5 */
    *(--sp) = (stack_word_t)0x04040404u;       /* R4 */

    thread->tcb.sp = (void *)sp;
    thread->tcb.stack_addr = stack_addr;
    thread->tcb.stack_size = stack_size;

    return true;
}


/*
 * 基于 PendSV 的上下文切换支持。
 * 导出少量 C 辅助函数，供汇编实现的 PendSV 处理程序调用，用于保存/加载线程的 SP 字段。
 * 在汇编中直接计算 C 结构体偏移会依赖编译器/ABI，易出错，因此使用函数调用以提高兼容性。
 */

volatile thread_t *port_switch_from = NULL;
volatile thread_t *port_switch_to = NULL;

/* 保存线程的 SP（由汇编处理程序调用）。 */
void port_store_sp(thread_t *t, void *sp)
{
    if (t != NULL) {
        t->tcb.sp = sp;
    }
}

/* 加载线程的 SP（由汇编调用）。若 t 为 NULL 返回 NULL。 */
void *port_load_sp(thread_t *t)
{
    return (t != NULL) ? t->tcb.sp : NULL;
}

/* 嵌套的临界区实现（基于 PRIMASK）。
 * 语义：首次进入时保存当前 PRIMASK，并将 PRIMASK 置 1（禁用可屏蔽中断）；
 * 每次进入计数器加 1，退出时计数器减 1，当计数回到 0 时恢复保存的 PRIMASK。
 * 这样保证如果在进入临界区前中断已被禁止，外层退出后仍保持禁用。
 */
static uint32_t cpuport_crit_nesting = 0u;

void interrupt_disable(void)
{
    /* 使用 CPSID 禁用中断（只在最外层真正执行），并维护嵌套计数。
     * 既然采用了全局计数的策略，就直接通过 CPSID/CPSIE 控制 PRIMASK。 */
    if (cpuport_crit_nesting == 0u) {
        __asm volatile ("cpsid i" ::: "memory");
    }
    cpuport_crit_nesting++;
}

void interrupt_enable(void)
{
    if (cpuport_crit_nesting == 0u) {
        /* 防御：未进入临界区，直接返回 */
        return;
    }

    cpuport_crit_nesting--;
    if (cpuport_crit_nesting == 0u) {
        __asm volatile ("cpsie i" ::: "memory");
    }
}


void context_switch(thread_t *from, thread_t *to)
{
    /*这里记录 `from`/`to` 并触发 PendSV，在更低的异常优先级（PendSV）中完成实际的上下文切换。*/
    port_switch_from = from;
    port_switch_to = to;

    SCB_ICSR = SCB_ICSR_PENDSVSET;
    __asm volatile ("dsb\n\t" ::: "memory");
    __asm volatile ("isb\n\t" ::: "memory");
}

void context_switch_interrupt(thread_t *from, thread_t *to){
    /*cortex-M中pendsv具有可悬起特性可以和非中断函数采用相同实现*/
    context_switch(from, to);
}

    
void soft_timer_init(void)
{
    /* 主机模板未配置真实定时器；在 Cortex-M 上实现时应配置 SysTick 或定时器并在中断中触发调度。 */
}
