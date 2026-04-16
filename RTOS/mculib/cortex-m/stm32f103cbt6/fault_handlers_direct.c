/* Directly linked fault handlers to ensure they appear in the final image
 * (placed in the same directory as startup.s so CMake will link the object
 * directly instead of leaving it inside an archive). This duplicates the
 * minimal debug handlers implemented in RTOS/src/fault_handlers.c.
 */

#include <stdint.h>

/* SCB registers */
#define SCB_CFSR   (*(volatile uint32_t *)0xE000ED28U)
#define SCB_HFSR   (*(volatile uint32_t *)0xE000ED2CU)
#define SCB_MMFAR  (*(volatile uint32_t *)0xE000ED34U)
#define SCB_BFAR   (*(volatile uint32_t *)0xE000ED38U)

volatile uint32_t fault_cfsr = 0;
volatile uint32_t fault_hfsr = 0;
volatile uint32_t fault_mmfar = 0;
volatile uint32_t fault_bfar = 0;
volatile uint32_t fault_sp = 0;

/* Extra diagnostic registers and stacks saved on fault */
volatile uint32_t fault_dfsr = 0;
volatile uint32_t fault_afsr = 0;
volatile uint32_t fault_shcsr = 0;
volatile uint32_t fault_icsr = 0;
volatile uint32_t fault_vtor = 0;

/* Snapshot of the top of PSP and MSP (in words). Increase size if needed. */
#define FAULT_STACK_SNAPSHOT_WORDS 16
volatile uint32_t fault_psp_stack[FAULT_STACK_SNAPSHOT_WORDS];
volatile uint32_t fault_msp_stack[FAULT_STACK_SNAPSHOT_WORDS];
static void capture_fault_info(void)
{
    fault_cfsr = SCB_CFSR;
    fault_hfsr = SCB_HFSR;
    fault_mmfar = SCB_MMFAR;
    fault_bfar = SCB_BFAR;

    /* capture additional SCB registers */
    fault_dfsr = (*(volatile uint32_t *)0xE000ED30U);
    fault_afsr = (*(volatile uint32_t *)0xE000ED3CU);
    fault_shcsr = (*(volatile uint32_t *)0xE000ED24U);
    fault_icsr = (*(volatile uint32_t *)0xE000ED04U);
    fault_vtor = (*(volatile uint32_t *)0xE000ED08U);

    /* capture both MSP and PSP values and a small snapshot of each stack */
    uint32_t msp_val = 0;
    uint32_t psp_val = 0;
    __asm volatile ("mrs %0, msp" : "=r" (msp_val) );
    __asm volatile ("mrs %0, psp" : "=r" (psp_val) );
    fault_sp = msp_val; /* keep fault_sp for compatibility (MSP used in handlers) */

    /* copy stack snapshots (guard against NULL pointers) */
    uint32_t i;
    uint32_t *p_psp = (uint32_t *)(psp_val);
    uint32_t *p_msp = (uint32_t *)(msp_val);
    for (i = 0; i < FAULT_STACK_SNAPSHOT_WORDS; ++i) {
        if (p_psp != 0) {
            fault_psp_stack[i] = *(volatile uint32_t *)(p_psp + i);
        } else {
            fault_psp_stack[i] = 0xFFFFFFFFu;
        }
        if (p_msp != 0) {
            fault_msp_stack[i] = *(volatile uint32_t *)(p_msp + i);
        } else {
            fault_msp_stack[i] = 0xFFFFFFFFu;
        }
    }
}

void HardFault_Handler(void)
{
    capture_fault_info();
    while (1) {
        __asm volatile ("nop");
    }
}

void MemManage_Handler(void)
{
    capture_fault_info();
    while (1) {
        __asm volatile ("nop");
    }
}

void BusFault_Handler(void)
{
    capture_fault_info();
    while (1) {
        __asm volatile ("nop");
    }
}

void UsageFault_Handler(void)
{
    capture_fault_info();
    while (1) {
        __asm volatile ("nop");
    }
}
