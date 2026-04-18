## 移植指南（port 层职责与实现要点）

本指南说明内核与移植层（port）的边界、port 层必须实现的函数及其语义，并给出 Cortex-M（STM32）常见实现要点与检查清单。

### port 层必须实现的函数（声明在 `RTOS/include/cpuport.h`）

- uint8_t interrupt_disable(void);
  - 语义：进入临界区，返回一个可以恢复的状态值（例如 PRIMASK 原始值或 BASEPRI 等级）；必须是可嵌套的（或上层处理嵌套计数）。

- void interrupt_enable(uint8_t level);
  - 语义：恢复由 `interrupt_disable` 返回的状态值。

- bool port_stack_init(thread_t *thread, void *stack_addr, uint32_t stack_size, void *thread_exit);
  - 语义：为新线程在其栈上构造初始“异常帧”或寄存器快照，使得当 port 恢复到该栈时，线程从 entry 函数开始运行；thread_exit 为线程返回时的兜底函数地址。

- void start_first_thread(thread_t *to);
  - 语义：在内核第一次调度时由核心调用，移植层需完成寄存器恢复并跳转到第一个线程的入口（通常汇编实现）。

- void context_switch(thread_t *from, thread_t *to);
  - 语义：在非中断上下文中切换线程；应保存 `from` 的必要寄存器到 `from->tcb.sp`，并恢复 `to->tcb.sp`。

- void context_switch_interrupt(thread_t *from, thread_t *to);
  - 语义：在中断上下文中发起切换（通常不会在中断处理器里做完整寄存器保存/恢复），常见实现：设置 PendSV/软中断并在 PendSV 中执行实际恢复。

> 注：port 层也可以提供 `is_in_interrupt()` 与 `get_tick()` 的低级实现，但仓库中部分这些接口在核心服务层有声明（见 `kservice.h`）。确保实现与核心调用约定一致。

### Cortex-M (STM32) 的参考实现要点

- 使用 SysTick 做系统 tick；在 `SysTick_Handler` 中调用内核的 tick 处理（`timer` 模块），该处理在中断上下文里可能会触发 `schedule()`。
- 在需要切换时由核心在中断或线程上下文调用 `context_switch` 或 `context_switch_interrupt`：通常 `context_switch_interrupt` 只是把 PendSV 标记为 pending（或在实现里保存少量寄存器），而实际保存/恢复在 `PendSV_Handler` 中完成。
- 优先级配置：把 `PendSV` 配置为最低优先级；`SysTick` 设置为低优先级但高于 `PendSV`，外设中断按需要设置更高优先级。
- `port_stack_init`：创建与编译器 ABI 一致的初始堆栈帧（xPSR、PC、LR、R12、R3、R2、R1、R0），并且把软件保存的寄存器（R4-R11）置为合适的初始值或 0，最终把 `thread->tcb.sp` 指向合适的位置。

### 移植检查清单（逐项）

1. 工具链：交叉编译器可用，能编译目标汇编；
2. 向量表 / startup：提供复位入口、向量表与初始堆栈指针；
3. 链接脚本：FLASH/SRAM、堆栈、data/bss 段正确放置；
4. port API：实现 `cpuport.h` 中所有声明并保证签名与语义；
5. tick 源：选择与实现 SysTick（或架构等价），并在 tick 中维护 `kernel_state.tick_counter` 与唤醒逻辑；
6. 中断优先级：设置 PendSV 最低优先级，并检查平台对优先级的位域与分组；
7. 栈对齐：确保 `port_stack_init` 构造的初始 SP 满足 ABI（例如 Cortex-M 要求 8 字节对齐）；
8. 原子性：实现 `interrupt_disable/enable` 以保证对就绪链表与位图的并发保护；
9. 基本测试：完成上下文切换、延时、互斥/信号量、消息队列的 smoke 测试；
10. 调试输出：提供 UART 或 semihosting 输出以便在早期阶段 debug（但生产需要可选关闭）。

### 示例：Cortex-M 的 `context_switch` 思路（伪代码）

1. 在 `schedule()` 中判断需要切换且不在中断中，调用 `context_switch(from, to)`；
2. `context_switch`（汇编）：
   - 保存 callee-saved 寄存器到 `from->tcb.sp`（例如 R4-R11）；
   - 更新 `from->tcb.sp`；
   - 恢复 `to->tcb.sp`，恢复寄存器并返回到线程上下文；

在中断上下文（例如 SysTick_Handler）触发切换时：
   - 内核调用 `context_switch_interrupt(from,to)`，该函数通常设置 PendSV pending 并在需要时把 `kernel_state.current_thread` 更新为 `to`；
   - PendSV Handler 中完成上面的寄存器保存/恢复步骤。

---

如果需要，我可以：
- 基于该指南生成 `mculib/cortex-m/` 下的 port 模板文件（`cpuport.c`、`context_gcc.s` 模板、startup 示例与 linker 脚本示例）；
- 或者为 RISC-V/其它架构生成相应模板。

回复“生成 Cortex-M 模板”或“生成 RISC-V 模板”我就开始生成并提交到仓库。 
