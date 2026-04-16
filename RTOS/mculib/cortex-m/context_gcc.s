.syntax unified
.cpu cortex-m3
.thumb

/* PendSV 中断处理程序，用于上下文切换。
 * 在被切出的线程的 PSP 上保存 R4-R11，通过 port_store_sp() 将 PSP 存入旧线程的 tcb.sp，
 * 从 port_load_sp() 加载新线程的 tcb.sp，恢复 R4-R11 并更新 PSP 指向新线程的上下文。
 * 然后通过异常返回（bx lr）从 PSP 弹出 xPSR..R0 并跳转到被切入线程的 PC。
 */

    .global PendSV_Handler
    .type PendSV_Handler, %function
PendSV_Handler:
    CPSID   I                   /* 禁止中断以保护上下文切换过程 */
    push {lr}                 /* 将 EXC_RETURN 保存到处理程序栈（MSP） */

    /* 读取当前线程栈指针（PSP） */
    mrs r0, psp
    /* 将被调用者保存寄存器 R4-R11 压入线程栈 */
    stmdb r0!, {r4-r11}

    /* r0 现在等于新的 SP（在推入 R4-R11 之后），将其保存到旧线程的 tcb.sp */
    ldr r3, =port_switch_from
    ldr r2, [r3]
    cbz r2, 1f
    /* call port_store_sp(from, sp) -- r0 = sp, r1 = ???; place args: r0=from, r1=sp */
    mov r1, r0        /* r1 = sp */
    mov r0, r2        /* r0 = from */
    bl port_store_sp
1:

    /* 加载要切入的线程指针 */
    ldr r3, =port_switch_to
    ldr r2, [r3]
    cbz r2, 2f
    /* 调用 port_load_sp(to) -> 返回 sp 到 r0 */
    mov r0, r2
    bl port_load_sp

    /* r0 现在指向保存 R4-R11 的位置（即在压入 R4-R11 之前的 SP） */
    /* 从要切入的栈中恢复 R4-R11 */
    ldmia r0!, {r4-r11}
    /* 将 PSP 更新为恢复后的位置（这样异常返回将弹出 xPSR..R0） */
    msr psp, r0

2:
    pop {lr}
    CPSIE   I                   /* 允许中断 */
    bx lr

    .size PendSV_Handler, .-PendSV_Handler

/* start_first_thread(thread_t *to): 在汇编中实现（r0 = to），用于从线程模式启动第一个线程。
 * 功能：读取线程的保存 SP，恢复 R4-R11，设置 PSP，切换到使用 PSP 的线程模式，并通过 EXC_RETURN
 * 恢复硬件异常帧（xPSR..R0）以跳转到线程入口。
 */

    .global start_first_thread
    .type start_first_thread, %function
start_first_thread: 
    /* 参数：r0 = thread_t *to */
    cmp r0, #0
    beq 1f

    svc 0
1:
    bx lr

    .size start_first_thread, .-start_first_thread



    .global SVC_Handler
    .type SVC_Handler, %function
SVC_Handler:

        /* 调用 port_load_sp(to) -> 返回 sp 到 r0 */
    bl port_load_sp

    /* r0 = sp（指向保存的 R4） */
    /* 从栈中恢复 R4-R11 并前进指针 */
    ldmia r0!, {r4-r11}

    /* 将 PSP 设置为 R4-R11 之后的位置（使异常返回弹出 xPSR..R0） */
    msr psp, r0
    
    ldr r0, =0xFFFFFFFD
    bx r0

    .size SVC_Handler, .-SVC_Handler


    .global interrupt_disable
    .type interrupt_disable, %function
interrupt_disable:
    MRS     R0, PRIMASK
    CPSID   I
    BX      LR


    .global interrupt_enable
    .type interrupt_enable, %function
interrupt_enable:
    MSR     PRIMASK, R0
    BX      LR

