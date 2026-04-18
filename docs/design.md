## RTOS 详细设计（核心部分）

本文件以仓库中实际实现为蓝本，明确内核核心（platform-independent）的数据结构、调度算法与核心 API 的语义。

### 设计目标与边界
- 核心（位于 `RTOS/src/`、头文件在 `RTOS/include/`）负责：线程抽象（TCB/就绪队列）、调度决策、同步原语的高层逻辑、超时/延时管理以及上层服务接口。
- 移植层（port，位于 `mculib/` 或 `RTOS/include/cpuport.h` 声明）负责与架构紧密相关的部分：中断屏蔽/恢复、线程初始栈帧初始化、首次启动线程、以及平台汇编实现的上下文切换。

核心与移植层的明确分工可以降低跨平台复杂度：核心只关心逻辑（谁要运行），移植层负责动作（如何切换）。

---

### 关键数据结构（来自 `RTOS/include/def.h`）

以下字段均为仓库实际代码定义（摘录并注释）：

```c
typedef struct tcb {
    const char *name;         /* 线程名称（仅保存指针） */
    thread_entry_t entry;     /* 线程入口函数 */
    void *arg;                /* 入口参数 */
    uint8_t priority;         /* 线程优先级（0..CONFIG_MAX_PRIORITIES-1） */

    void *sp;                 /* 当前保存的栈指针（用于上下文切换） */
    void *stack_addr;         /* 线程栈缓冲区起始地址（栈向下增长） */
    uint32_t stack_size;      /* 线程栈缓冲区大小（字节） */

    thread_state_t state;     /* 线程当前状态 */
    uint32_t wake_tick;       /* 延时/唤醒时间点（tick） */
    uint32_t event_flags;     /* 事件位集合 */
    uint8_t event_mode;       /* 事件等待模式（OR/AND 等） */
    void *ipc_msg_buf;        /* IPC 缓冲区指针（消息队列使用） */
} tcb_t;

typedef struct kernel_thread {
    list_t list;       /* 列表节点（就绪/等待链表） */
    list_t ipc_list;   /* IPC 等待链表节点 */
    tcb_t tcb;         /* 线程控制块 */
} thread_t;

typedef struct {
    ready_list_t ready_lists[CONFIG_MAX_PRIORITIES]; /* 每个优先级的就绪链表 */
    thread_list_t wait_threads_list; /* 全局等待（延时等）链表 */
    thread_t *current_thread;       /* 当前运行线程 */
    uint32_t ready_bitmap;          /* 优先级位图，用于快速查找最高优先级 */
    uint32_t tick_counter;          /* 系统节拍 */
    uint32_t thread_counter;        /* 线程统计 */
    uint32_t irq_nesting;           /* 中断嵌套计数 */
    bool in_interrupt;              /* 是否处于中断 */
    bool kernel_started;            /* 调度器是否已启动 */
} kernel_state_t;
```

设计要点：
- 每个优先级维护一个就绪链表（FIFO），并配合 `ready_bitmap` 做 O(1) 最高就绪优先级查找；
- TCB 中保存 `sp` 字段，移植层需维护 `sp` 的语义（对应于架构上保存/恢复的寄存器集合）；
- `wake_tick` 用于实现基于 tick 的延时/唤醒机制；计时器模块维护等待链表并在 tick 到期时唤醒线程。

---

### 核心 API（核心实现提供／暴露给应用）

以下 API 已在仓库头文件中声明（摘自 `RTOS/include/`）：
- bool thread_init(thread_t *thread, const char *name, thread_entry_t entry, void *arg, uint8_t priority, void *stack_addr, uint32_t stack_size);
- void thread_delay(uint32_t ticks);
- void thread_yield(void);
- void app_thread_init(void); // 创建示例主线程/idle
- thread_t *get_current_thread(void);
- uint32_t get_tick(void);
- void schedule(void);

语义说明：
- `thread_init`：只负责创建并将线程放入就绪队列，调用 `port_stack_init` 为线程设置初始栈帧；不直接进行首次上下文切换；
- `thread_delay`：计算 wake_tick、将当前线程设置为 BLOCKED 并插入等待链表，随后调用 `schedule()`；
- `thread_yield`：把当前线程状态设为 READY 并调用 `schedule()`；
- `get_current_thread`/`get_tick`：提供系统状态查询；`is_in_interrupt` 用于判定调度调用应走哪条路径（中断里或线程里）。

核心不直接实现上下文切换汇编，所有与寄存器保存/恢复直接相关的代码在 port（cpuport）层实现。

---

### 调度算法与复杂度

实现要点（见 `RTOS/src/scheduler.c`）：

- 就绪结构：每个优先级一个链表 + 全局位图 `ready_bitmap`；
- 查找最高优先级：通过 `highest_ready_priority()` 使用 __builtin_clz 或 nibble table（fallback）实现，时间复杂度 O(1)（或非常小的常量）；
- 调度时机：在 tick、在阻塞/唤醒、在 `thread_yield()` 等触发；schedule() 在禁中断保护下读取 `highest_ready_priority()` 决定是否切换；
- 切换策略：如果当前线程优先级 >= 最高就绪优先级，则不切换；否则把当前线程返回就绪链表并执行上下文切换。

优点：位图 + 链表组合能以常数时间定位下一个运行线程，并保持同优先级的 FIFO 行为。

---

### 并发控制与临界区

- 所有修改调度数据结构（就绪链表/位图/当前线程）必须在临界区保护下完成（示例使用 `interrupt_disable()`/`interrupt_enable()`）。
- 端点：临界区应尽量短，不在临界区内执行可能阻塞的操作。

---

### 上下文切换的分工（核心 vs port）

核心负责：
- 决定“谁运行”（调度逻辑），在决定后调用：
  - `start_first_thread(thread_t *to)`：用于首次启动调度的入口（在没有当前线程时）
  - `context_switch(current, thread)`：线程上下文切换（线程上下文在非中断上下文）
  - `context_switch_interrupt(current, thread)`：在中断上下文触发的切换，通常设置 PendSV 或做特定处理

移植层（port/cpuport）必须实现：
- `port_stack_init(thread_t *thread, void *stack_addr, uint32_t stack_size, void *thread_exit)`：按架构规则在栈上构造初始异常帧/寄存器，返回初始 sp；
- `start_first_thread(thread_t *to)`：加载第一个线程的上下文并跳转到线程入口（通常汇编实现）；
- `context_switch` / `context_switch_interrupt`：保存 caller 寄存器到 `from->tcb.sp`，恢复 `to->tcb.sp`；在 Cortex-M 上通常通过触发 PendSV 并在 PendSV_Handler 内完成寄存器保存/恢复；
- `interrupt_disable()` / `interrupt_enable(level)`：用于实现临界区（返回与恢复优先级等级或 PRIMASK）；
- （可选）`is_in_interrupt()`、`get_tick()`：这些也可能和架构相关，或由核心提供但依赖底层 tick 源。

将上下文切换实现放在 port 的理由：寄存器集合、异常帧与 ABI 在各架构间差异很大，汇编实现放在移植层更清晰。

---

如果你同意，我下一步会把上面的内容整理成 `docs/design.md`（已创建），并把 `docs/porting.md`（移植指南）创建到仓库中，包含必须实现的 port API 列表、Cortex-M 的 PendSV/SysTick 示例与移植检查清单。

如需我马上把 `docs/porting.md` 也写好并提交，请回复“继续：生成 port 文档”。
