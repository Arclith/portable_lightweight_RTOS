

#include <stdint.h>
#include "stm32f1xx.h"

extern int kprintf(const char *fmt, ...);

void do_print_fault_info(uint32_t *sp)
{   
    kprintf("fault occurred:\r\n");
    kprintf("CFSR = 0x%08lX\r\n", (unsigned long)SCB->CFSR);
    kprintf("HFSR = 0x%08lX\r\n", (unsigned long)SCB->HFSR);
    kprintf("DFSR = 0x%08lX\r\n", (unsigned long)SCB->DFSR);
    kprintf("MMFAR = 0x%08lX\r\n", (unsigned long)SCB->MMFAR);
    kprintf("BFAR = 0x%08lX\r\n", (unsigned long)SCB->BFAR);
    kprintf("AFSR = 0x%08lX\r\n", (unsigned long)SCB->AFSR);
    kprintf("R0 = 0x%08lX\r\n", (unsigned long)sp[0]);
    kprintf("R1 = 0x%08lX\r\n", (unsigned long)sp[1]);
    kprintf("R2 = 0x%08lX\r\n", (unsigned long)sp[2]);
    kprintf("R3 = 0x%08lX\r\n", (unsigned long)sp[3]);
    kprintf("R12 = 0x%08lX\r\n", (unsigned long)sp[4]);
    kprintf("LR = 0x%08lX\r\n", (unsigned long)sp[5]);
    kprintf("PC = 0x%08lX\r\n", (unsigned long)sp[6]);
    kprintf("xPSR = 0x%08lX\r\n", (unsigned long)sp[7]);
}

__attribute__((naked)) void HardFault_Handler(void)
{
    __asm volatile(
        "TST LR, #4\n"
        "ITE EQ\n"
        "MRSEQ R0, MSP\n"
        "MRSNE R0, PSP\n"
        "BL do_print_fault_info\n"
        "1:\n"
        "B 1b\n"
    );
}

__attribute__((naked)) void MemManage_Handler(void)
{
    __asm volatile(
        "TST LR, #4\n"
        "ITE EQ\n"
        "MRSEQ R0, MSP\n"
        "MRSNE R0, PSP\n"
        "BL do_print_fault_info\n"
        "1:\n"
        "B 1b\n"
    );
}

__attribute__((naked)) void BusFault_Handler(void)
{
    __asm volatile(
        "TST LR, #4\n"
        "ITE EQ\n"
        "MRSEQ R0, MSP\n"
        "MRSNE R0, PSP\n"
        "BL do_print_fault_info\n"
        "1:\n"
        "B 1b\n"
    );
}

__attribute__((naked)) void UsageFault_Handler(void)
{
    __asm volatile(
        "TST LR, #4\n"
        "ITE EQ\n"
        "MRSEQ R0, MSP\n"
        "MRSNE R0, PSP\n"
        "BL do_print_fault_info\n"
        "1:\n"
        "B 1b\n"
    );
}
