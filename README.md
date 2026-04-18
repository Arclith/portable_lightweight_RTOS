# 可移植 RTOS 内核

## 一、项目简介

本项目是一个从零开始实现的轻量级、可移植的抢占式 RTOS（实时操作系统）内核框架。项目采用分层架构设计，核心代码完全平台无关，移植层通过标准接口与核心交互，支持 ARM Cortex-M、RISC-V 等多种架构。

项目包含完整的 RTOS 内核实现（线程管理、优先级调度、IPC 通信、中断管理、系统定时器等核心模块），并提供了 STM32F103CBT6 平台的完整移植示例。STM32 部分不仅实现了内核到硬件平台的移植，还包含了对 RTOS 各项功能的验证和测试代码，涵盖线程调度、信号量、互斥锁、消息队列、事件标志组等核心功能的实际运行验证，可作为学习 RTOS 原理和嵌入式实时系统开发的参考实现。

### 核心亮点

- **完整的 RTOS 内核设计**：从零实现抢占式优先级调度器，采用位图 + 就绪队列数据结构，实现 O(1) 调度复杂度；支持线程状态机管理（READY/RUNNING/BLOCKED/SUSPENDED），提供信号量、互斥锁（含优先级继承防反转）、消息队列（环形缓冲区实现）、事件标志组（OR/AND 模式）等丰富的 IPC 通信原语
- **高可移植性架构**：采用清晰的分层设计，核心代码（线程管理、调度器、IPC、中断管理等）完全平台无关，移植层通过标准接口（cpuport.h）与核心交互；已实现 ARM Cortex-M3 架构移植，预留 RISC-V 架构接口，支持通过替换 Port 层快速适配不同 MCU 平台
- **完善的调试支持**：内置 kprintf 内核打印服务，提供了 ASSERT 断言机制，断言失败时输出文件路径、行号和表达式信息；提供堆栈溢出检测,线程栈溢出时打印错误信息和对应线程；提供 Fault 异常处理程序，发生 Fault 时自动打印 SCB 状态寄存器和 8 个异常入栈寄存器（R0-R3、R12、LR、PC、xPSR），便于快速定位运行时错误
- **自主搭建完整工具链**：从底层搭建完整的开发工具链，包括 CMake 构建系统配置、arm-none-eabi-gcc 交叉编译工具、链接脚本设计、启动文件编写、stlink烧录和gdb调试，实现从源码编译、链接到生成 ELF/HEX 文件的完整构建流程，支持一键编译烧录调试
- **STM32 完整移植与验证**：完成 RTOS 内核在 STM32F103CBT6（Cortex-M3）平台的移植实现，包括 PendSV 上下文切换、SVC 首次启动线程、SysTick 系统节拍源配置；通过实际测试代码验证内核各项功能的正确性，涵盖线程调度、同步机制、通信机制、中断管理和延时功能等核心模块

## 二、目录

- [可移植 RTOS 内核](#可移植-rtos-内核)
  - [一、项目简介](#一项目简介)
    - [核心亮点](#核心亮点)
  - [二、目录](#二目录)
  - [三、项目目录结构](#三项目目录结构)
  - [四、核心特性](#四核心特性)
  - [五、RTOS 详细设计](#五rtos-详细设计)
    - [5.1 架构分层](#51-架构分层)
    - [5.2 线程管理](#52-线程管理)
      - [5.2.1 线程控制块 (TCB)](#521-线程控制块-tcb)
      - [5.2.2 线程对象类型](#522-线程对象类型)
      - [5.2.3 线程状态机](#523-线程状态机)
      - [5.2.4 栈溢出检测](#524-栈溢出检测)
      - [5.2.5 线程 API](#525-线程-api)
    - [5.3 调度算法](#53-调度算法)
      - [5.3.1 就绪链表](#531-就绪链表)
      - [5.3.2 调度流程](#532-调度流程)
      - [5.3.3 最高优先级查找](#533-最高优先级查找)
      - [5.3.4 上下文切换的分工](#534-上下文切换的分工)
    - [5.4 线程阻塞与唤醒](#54-线程阻塞与唤醒)
    - [5.5 中断管理](#55-中断管理)
    - [5.6 IPC 通信机制](#56-ipc-通信机制)
      - [5.6.1 信号量 (Semaphore)](#561-信号量-semaphore)
      - [5.6.2 互斥锁 (Mutex)](#562-互斥锁-mutex)
      - [5.6.3 消息队列 (Message Queue)](#563-消息队列-message-queue)
      - [5.6.4 事件标志组 (Event)](#564-事件标志组-event)
      - [5.6.5 IPC API 及用法](#565-ipc-api-及用法)
  - [六、STM32 移植与内核功能验证](#六stm32-移植与内核功能验证)
    - [6.1 硬件平台](#61-硬件平台)
    - [6.2 移植层文件](#62-移植层文件)
    - [6.3 核心 API 实现](#63-核心-api-实现)
      - [6.3.1 开关中断与嵌套保护](#631-开关中断与嵌套保护)
      - [6.3.2 首次启动线程 (SVC)](#632-首次启动线程-svc)
      - [6.3.3 PendSV 上下文切换](#633-pendsv-上下文切换)
    - [6.4 SysTick 节拍源](#64-systick-节拍源)
    - [6.5 板级初始化](#65-板级初始化)
    - [6.6 RTOS 功能验证与测试](#66-rtos-功能验证与测试)
  - [七、移植指南](#七移植指南)
    - [7.1 移植步骤](#71-移植步骤)
    - [7.2 Port 层 API 清单](#72-port-层-api-清单)
    - [7.3 移植检查清单](#73-移植检查清单)
  - [八、构建方法](#八构建方法)
    - [8.1 环境要求](#81-环境要求)
    - [8.2 构建命令](#82-构建命令)
    - [8.3 构建产物](#83-构建产物)
  - [九、配置选项](#九配置选项)
  - [十、使用示例](#十使用示例)
    - [10.1 创建线程](#101-创建线程)
    - [10.2 使用信号量](#102-使用信号量)
    - [10.3 使用消息队列](#103-使用消息队列)
    - [10.4 使用事件标志组](#104-使用事件标志组)
  - [十一、许可证](#十一许可证)

---

## 三、项目目录结构

```text
rtos_kernel/
├── CMakeLists.txt                    # 顶层构建脚本
├── CMakePresets.json                 # CMake 预设配置
├── README.md                         # 本文档
├── docs/                             # 设计文档
│   ├── architecture.md               # 分层架构说明
│   ├── design.md                     # 核心设计说明
│   └── porting.md                    # 移植指南
│
├── RTOS/                             # RTOS 内核源码
│   ├── include/                      # 公共头文件
│   │   ├── config.h                  # 内核配置（线程数、优先级数等）
│   │   ├── def.h                     # 基础类型、链表、数据结构定义
│   │   ├── kernel.h                  # 内核统一入口（包含所有头文件）
│   │   ├── thread.h                  # 线程 API
│   │   ├── scheduler.h               # 调度器 API
│   │   ├── timer.h                   # 节拍与定时器 API
│   │   ├── ipc.h                     # IPC 原语 API（信号量/互斥锁/消息队列/事件）
│   │   ├── irq.h                     # 中断管理 API
│   │   ├── kservice.h                # 内核服务
│   │   └── cpuport.h                 # 移植层接口声明
│   │
│   ├── src/                          # 内核核心实现（平台无关）
│   │   ├── thread.c                  # 线程创建、延时、让出
│   │   ├── scheduler.c               # 调度器（位图 + 就绪队列）
│   │   ├── timer.c                   # 系统节拍处理、延时队列管理
│   │   ├── ipc.c                     # 信号量、互斥锁、消息队列、事件标志组
│   │   ├── irq.c                     # 中断上下文管理
│   │   └── kservice.c                # 内核服务实现
│   │
│   └── mculib/                       # 架构移植层
│       ├── cortex-m/                 # ARM Cortex-M 移植
│       │   ├── cpuport.c             # Cortex-M 接口实现（栈帧初始化、PendSV 触发）
│       │   ├── context_gcc.s         # ARM 汇编（PendSV_Handler、SVC_Handler、中断开关）
│       │   └── stm32f103cbt6/        # STM32F103CBT6 板级支持
│       │       ├── board.c           # 板级初始化（时钟、HAL、UART）
│       │       ├── startup.s         # 启动文件（向量表、复位入口）
│       │       ├── link.ld           # 链接脚本（FLASH/SRAM 布局）
│       │       └── fault_handlers_direct.c  # 异常处理（HardFault 等）
│       │
│       └── RISC-V/                   # RISC-V 移植（预留）
│           └── cpuport.c
│
├── stm32f103cbt6/                    # STM32 上对内核进行验证和测试
│   ├── application/
│   │   ├── threads/
│   │   │   └── main_thread.c         # 主线程示例
│   │   ├── drivers/
│   │   │   ├── LED.c / LED.h         # LED 驱动
│   │   │   ├── drv_uart.c / .h       # UART 驱动
│   │   │   └── syscalls.c            # 系统调用（printf 重定向）
│   │   └── stm32f1xx_hal_conf.h      # HAL 库配置
│   ├── Drivers/                      # STM32 HAL 库与 CMSIS
│   │   ├── STM32F1xx_HAL_Driver/
│   │   └── CMSIS/
│   └── build/                        # target - stm32 构建产物
│       ├── stm32.elf                 # 最终可执行文件
│       ├── stm32.hex                 # Intel HEX 格式
│       └── stm32.map                 # 链接映射文件
│
├── cmake/
│   └── toolchains/
│       └── arm-none-eabi-gcc.cmake   # 交叉编译工具链文件
│
└── build/                            # 构建输出
    └── librtos.a                     # RTOS 内核静态库
```

---

## 四、核心特性

- **抢占式优先级调度**：支持多优先级，同优先级 FIFO 轮转
- **O(1) 调度复杂度**：位图 + 链表组合，常数时间查找最高就绪优先级
- **丰富的 IPC 原语**：信号量、互斥锁（含优先级继承）、消息队列、事件标志组
- **中断安全**：阻塞函数自动检测中断上下文，中断中调用带超时的阻塞操作会触发断言
- **分层可移植设计**：核心代码平台无关，移植层通过标准接口对接
- **断言调试支持**：支持 ASSERT，失败时输出文件/行号/表达式
- **CMake 构建系统**：支持交叉编译，自动生成 ELF/HEX 文件

---

## 五、RTOS 详细设计

### 5.1 架构分层

```
┌─────────────────────────────────────────┐
│           应用层 (Application)           │
│     线程创建、IPC 调用、业务逻辑          │
├─────────────────────────────────────────┤
│           内核核心 (Kernel Core)         │
│  thread | scheduler | timer | ipc | irq │
│         （平台无关，纯 C 实现）           │
├─────────────────────────────────────────┤
│           移植层 (Port / mculib)         │
│  cpuport.c | context_gcc.s | board.c    │
│    （架构相关，汇编 + C 实现）            │
├─────────────────────────────────────────┤
│           硬件抽象 (Hardware)            │
│         Cortex-M / RISC-V / ...         │
└─────────────────────────────────────────┘
```

**依赖方向**：核心 → 移植层接口（单向依赖），核心不直接访问硬件寄存器。

### 5.2 线程管理

#### 5.2.1 线程控制块 (TCB)

定义在 [def.h](file:///d:/STM32_project/rtos_kernel/RTOS/include/def.h#L30-L50)：

```c
typedef struct tcb {
    const char *name;           // 线程名称
    thread_entry_t entry;       // 入口函数
    void *arg;                  // 入口参数
    uint8_t priority;           // 优先级 (0 ~ CONFIG_MAX_PRIORITIES-1)
    void *sp;                   // 当前栈指针（上下文切换用）
    void *stack_addr;           // 栈起始地址
    uint32_t stack_size;        // 栈大小
    thread_state_t state;       // 线程状态：READY/RUNNING/BLOCKED/SUSPENDED
    uint32_t wake_tick;         // 唤醒节拍（用于延时）
    uint32_t event_flags;       // 等待的事件标志
    uint8_t event_mode;         // 事件等待模式（OR/AND）
    void *ipc_msg_buf;          // IPC 消息缓冲区指针
} tcb_t;
```

#### 5.2.2 线程对象类型

```c
typedef struct kernel_thread {
    list_t list;       // 用于链接到就绪/等待队列的节点
    list_t ipc_list;   // 用于 IPC 等待队列的节点
    tcb_t tcb;         // 线程控制块（实际线程元数据）
} thread_t;
```

**说明**：

- `thread_t` 是应用层使用的完整线程对象
- 包含两个链表节点：`list` 用于就绪队列管理，`ipc_list` 用于 IPC 等待队列管理
- `tcb` 成员存储线程的实际元数据（优先级、状态、栈信息等）

#### 5.2.3 线程状态机

```mermaid
stateDiagram-v2
    [*] --> READY: 创建线程
    READY --> RUNNING: 调度器选中
    RUNNING --> READY: 时间片到/主动让出
    RUNNING --> READY: 被高优先级抢占
    RUNNING --> BLOCKED: 等待IPC/延时
    BLOCKED --> READY: 事件到达/超时唤醒
```

#### 5.2.4 栈溢出检测

**原理**：

- 线程创建时，将整个栈缓冲区填充为 `0xA5`
- 每次调度切换时，检查栈底起第 8-12 字节（留 8 字节余量）是否仍为 `0xA5A5A5A5`
- 若该值被修改，说明栈已溢出，打印线程名称和栈信息后进入死循环

**实现**：

```c
// thread.c: 创建线程时填充整个栈
memset(stack_addr, 0xA5, stack_size);

// kservice.c: 溢出检测函数，检测到溢出直接打印并死循环
void thread_stack_overflow_check(const thread_t *thread)
{
    if (*(volatile uint32_t *)((uint8_t *)thread->tcb.stack_addr + 8) != 0xA5A5A5A5u) {
        kprintf("STACK OVERFLOW: thread '%s', stack_addr=%p, stack_size=%lu\r\n",
                thread->tcb.name, thread->tcb.stack_addr, thread->tcb.stack_size);
        while (1) {}
    }
}

// scheduler.c: 调度时检查
thread_stack_overflow_check(current);
```

**调试支持**：

- 通过内存查看栈区域，`0xA5` 表示未使用区域
- 若栈底第 8-12 字节被覆盖，可快速定位栈溢出问题

#### 5.2.5 线程 API

| 函数               | 说明                   |
| ------------------ | ---------------------- |
| `thread_init()`  | 创建线程并加入就绪队列 |
| `thread_delay()` | 延时指定 tick 数       |
| `thread_yield()` | 主动让出 CPU           |

### 5.3 调度算法

#### 5.3.1 就绪链表

- **就绪队列数组**：每个优先级维护一个双向链表（FIFO）
- **优先级位图**：`ready_bitmap` 的每一位对应一个优先级是否有就绪线程

#### 5.3.2 调度流程

定义在 [scheduler.c](file:///d:/STM32_project/rtos_kernel/RTOS/src/scheduler.c)：

1. 在临界区中读取 `ready_bitmap`
2. 通过 `highest_ready_priority()` 获取最高就绪优先级（O(1)）
3. 比较当前线程与最高就绪线程优先级：
   - 当前线程优先级 >= 最高就绪优先级：不切换
   - 否则：当前线程放回就绪队列，切换到最高优先级线程
4. 根据是否在中断上下文调用 `context_switch()` 或 `context_switch_interrupt()`

#### 5.3.3 最高优先级查找

支持两种实现：

- **CLZ 指令**：启用 `CONFIG_READY_BITMAP_USE_CLZ` 时使用 `__builtin_clz`
- **Nibble 查表法**：默认回退方案，4 位一组查表定位最高位

#### 5.3.4 上下文切换的分工

| 职责            | 核心层                        | 移植层                            |
| --------------- | ----------------------------- | --------------------------------- |
| 决定"谁运行"    | `schedule()`                | -                                 |
| 保存/恢复寄存器 | -                             | 架构相关实现（如 PendSV_Handler） |
| 首次启动线程    | 调用 `start_first_thread()` | 实现（如 SVC 触发）               |

### 5.4 线程阻塞与唤醒

**等待队列**：

- 按 `wake_tick` 升序排列的链表
- 插入时按时间顺序定位，保证到期线程总在链表前端
- 支持 `WAIT_FOREVER`（永久等待的线程插入队尾）

**阻塞场景**：

- 线程调用延时 API（`thread_delay()`）时加入等待队列
- 线程等待 IPC 带超时时加入等待队列

定义在 [timer.c](file:///d:/STM32_project/rtos_kernel/RTOS/src/timer.c)：

**唤醒时机**：

1. **系统 tick 中断**：`systick_handler()` 中调用 `wait_thread_wake()` 扫描延时队列，唤醒到期线程
2. **IPC 释放操作**：`sem_release()`、`mutex_release()` 直接唤醒等待链表头部的线程
3. **消息队列收发**：`mq_send()` 成功后唤醒等待接收的线程，`mq_recv()` 成功后唤醒等待发送的线程
4. **事件标志组设置**：`event_set()` 遍历等待链表，唤醒所有满足条件的线程

### 5.5 中断管理

通过 `kernel_obj` 中的 `irq_nesting`（嵌套计数）和 `in_interrupt`（中断标志）两个字段实现API内部自动判断上下文,用户无需显式区分两套API：

- **进入中断 (`irq_enter`)**：在临界区内递增 `irq_nesting` 并设置 `in_interrupt = true`，标记进入中断上下文
- **退出中断 (`irq_leave`)**：在临界区内递减 `irq_nesting`，当计数归零时设置 `in_interrupt = false`，标记退出所有中断
- **调度决策**：`is_in_interrupt()` 返回 `in_interrupt` 的值，IPC 阻塞函数根据此值自动判断是否允许阻塞
- **中断安全**：所有可能阻塞的 IPC 函数（`sem_take`、`mq_send`、`mq_recv`、`event_wait`）内部自动检测中断上下文，若在中断中调用且超时时间不为 0，则触发断言失败;互斥锁api在中断中被调用直接触发断言失败
- **使用规范**：在板级中断处理程序中，必须在开头调用 `irq_enter()`、结尾调用 `irq_leave()`

**API**：

| 函数                                 | 说明                             |
| ------------------------------------ | -------------------------------- |
| `void irq_enter(void)`             | 标记进入中断上下文，递增嵌套计数 |
| `void irq_leave(void)`             | 标记离开中断上下文，递减嵌套计数 |
| `uint32_t irq_nesting_level(void)` | 获取当前中断嵌套层级             |
| `bool is_in_interrupt(void)`       | 判断是否处于中断上下文           |

```c
// 示例：外设中断处理程序
void USART1_IRQHandler(void)
{
    irq_enter();

    // ... 处理中断 ...

    irq_leave();
}

// 示例：IPC 函数自动检测中断上下文
// 线程中调用：可阻塞等待
mq_send(&mq, &data, 1000);

// 中断中调用：timeout_ms 必须为 0，否则触发断言
mq_send(&mq, &data, 0);  // 非阻塞，队列满时立即返回 IPC_FULL
```

### 5.6 IPC 通信机制

定义在 [ipc.c](file:///d:/STM32_project/rtos_kernel/RTOS/src/ipc.c)：

#### 5.6.1 信号量 (Semaphore)

```c
typedef struct {
    int32_t count;                  // 信号量计数值
    thread_list_t wait_threads_list; // 等待线程链表
} sem_t;
```

**实现原理**：

- **数据结构**：由计数值和等待线程链表组成
- **获取信号量 (`sem_take`)**：
  - 进入临界区后检查计数
  - 若 `count > 0`：直接递减并返回
  - 若 `count == 0` 且超时 > 0：检查是否在中断中，若是则触发断言；否则将当前线程加入等待链表，设置 `wake_tick` 为当前 tick + 超时值，从就绪队列移除并插入延时等待队列，触发调度
  - 若 `count == 0` 且超时 == 0：立即返回 IPC_TIMEOUT
- **释放信号量 (`sem_release`)**：
  - 检查是否有等待线程
  - 若有：从链表头部取出一个线程，状态改为 READY 并放回就绪队列
  - 若无：直接递增计数

#### 5.6.2 互斥锁 (Mutex)

```c
typedef struct {
    int32_t hold;                   // 锁定状态（1=空闲，0=锁定）
    thread_t *owner;                // 当前持有者线程
    uint8_t original_priority;      // 持有者原始优先级
    thread_list_t wait_threads_list; // 等待线程链表
} mutex_t;
```

**实现原理**：

- **数据结构**：通过 `hold` 字段表示锁定状态，`owner` 记录持有者，`original_priority` 保存原始优先级
- **获取互斥锁 (`mutex_take`)**：
  - 首次获取：设置 `hold=0`，记录 `owner` 和原始优先级
  - 递归获取：同一线程再次获取时直接返回（支持递归锁）
  - 被其他线程持有：若当前线程优先级更高，触发**优先级继承**——临时将持有者优先级提升到当前线程优先级，避免优先级反转
  - 超时等待：逻辑与信号量相同，中断中调用带超时版本会触发断言
- **释放互斥锁 (`mutex_release`)**：
  - 恢复持有者原始优先级
  - 检查等待线程：若有，将锁所有权转移给等待链表头部线程（更新 `owner` 和 `original_priority`）
  - 若无等待线程：重置 `hold=1`，清空 `owner`

#### 5.6.3 消息队列 (Message Queue)

```c
typedef struct {
    void *msg_pool;                 // 消息池内存
    uint32_t msg_size;              // 单条消息大小
    uint32_t max_msgs;              // 最大消息数
    uint32_t used;                  // 已用消息数
    uint32_t in_index;              // 入队索引
    uint32_t out_index;             // 出队索引
    thread_list_t wait_send_list;   // 等待发送的线程链表
    thread_list_t wait_recv_list;   // 等待接收的线程链表
} mq_t;
```

**实现原理**：

- **数据结构**：基于环形缓冲区实现，由外部提供内存池 `msg_pool`
- **发送消息 (`mq_send`)**：
  - 在临界区内检查队列是否已满
  - 未满：按 `in_index` 计算写入位置，逐字节拷贝消息数据，更新索引和 `used` 计数
  - 若有等待接收的线程：唤醒一个
  - 队列满且超时 > 0：检查是否在中断中，若是则触发断言；否则发送线程加入 `wait_send_list` 阻塞等待
  - 队列满且超时 == 0：立即返回 IPC_FULL
- **接收消息 (`mq_recv`)**：
  - 从 `out_index` 读取数据，逻辑与发送对称
  - 队列空且超时 > 0：检查是否在中断中，若是则触发断言；否则接收线程加入 `wait_recv_list` 阻塞
  - 队列空且超时 == 0：立即返回 IPC_EMPTY
- **自动唤醒机制**：
  - 每次发送成功后检查 `wait_recv_list`
  - 每次接收成功后检查 `wait_send_list`
  - 实现生产者-消费者自动唤醒

#### 5.6.4 事件标志组 (Event)

```c
typedef struct {
    uint32_t flags;                 // 事件标志位
    thread_list_t wait_threads_list; // 等待线程链表
} event_t;
```

**实现原理**：

- **数据结构**：使用 32 位 `flags` 字段存储事件状态，每个位代表一个事件
- **等待事件 (`event_wait`)**：
  - 先检查事件是否满足
  - OR 模式（`mode=0`）：`flags & wait_flags` 非零即满足
  - AND 模式（`mode=1`）：`(flags & wait_flags) == wait_flags` 才满足
  - 若已满足：直接返回
  - 若未满足且超时 > 0：检查是否在中断中，若是则触发断言；否则将等待参数保存到当前线程 TCB，加入等待链表并阻塞
  - 若未满足且超时 == 0：立即返回 IPC_TIMEOUT
- **设置事件 (`event_set`)**：
  - 使用 `flags |= set_flags` 设置标志位
  - 遍历等待链表，对每个线程按其等待模式检查是否满足
  - 满足的线程：从链表移除并加入就绪队列，将当前 `flags` 值写入线程 TCB 中保存的 `recved_flags` 指针
- **清除事件 (`event_clear`)**：
  - 使用 `flags &= ~clear_flags` 清除指定标志位

#### 5.6.5 IPC API 及用法

**信号量 API**：

| 函数                                                  | 说明                         |
| ----------------------------------------------------- | ---------------------------- |
| `void sem_init(sem_t *sem, int32_t initial_count)`  | 初始化信号量，设置初始计数   |
| `int32_t sem_take(sem_t *sem, uint32_t timeout_ms)` | 获取信号量，不可用时阻塞等待 |
| `int32_t sem_release(sem_t *sem)`                   | 释放信号量，唤醒等待线程     |

```c
// 示例：二值信号量（初始计数为 0）
sem_t sem;
sem_init(&sem, 0);

// 线程 A：等待信号
sem_take(&sem, WAIT_FOREVER);

// 线程 B：发送信号
sem_release(&sem);
```

**互斥锁 API**：

| 函数                                                        | 说明                             |
| ----------------------------------------------------------- | -------------------------------- |
| `void mutex_init(mutex_t *mutex)`                         | 初始化互斥锁                     |
| `int32_t mutex_take(mutex_t *mutex, uint32_t timeout_ms)` | 获取互斥锁，支持递归和优先级继承 |
| `int32_t mutex_release(mutex_t *mutex)`                   | 释放互斥锁，恢复持有者优先级     |

```c
// 示例：保护共享资源
mutex_t mtx;
mutex_init(&mtx);

mutex_take(&mtx, WAIT_FOREVER);
// ... 访问共享资源 ...
mutex_release(&mtx);
```

**消息队列 API**：

| 函数                                                                                | 说明                   |
| ----------------------------------------------------------------------------------- | ---------------------- |
| `int32_t mq_init(mq_t *mq, void *msg_pool, uint32_t msg_size, uint32_t max_msgs)` | 初始化消息队列         |
| `int32_t mq_send(mq_t *mq, const void *msg, uint32_t timeout_ms)`                 | 发送消息，队列满时阻塞 |
| `int32_t mq_recv(mq_t *mq, void *msg_buf, uint32_t timeout_ms)`                   | 接收消息，队列空时阻塞 |

```c
// 示例：创建可容纳 10 条 uint32_t 消息的队列
mq_t mq;
uint8_t pool[10 * sizeof(uint32_t)];
mq_init(&mq, pool, sizeof(uint32_t), 10);

// 线程中调用：可阻塞等待
uint32_t data = 42;
mq_send(&mq, &data, WAIT_FOREVER);

uint32_t recv;
mq_recv(&mq, &recv, WAIT_FOREVER);

// 中断中调用：timeout_ms 必须为 0，否则触发断言
// 队列满/空时立即返回 IPC_FULL/IPC_EMPTY，不阻塞
mq_send(&mq, &data, 0);
mq_recv(&mq, &recv, 0);
```

**事件标志组 API**：

| 函数                                                                                                                   | 说明                             |
| ---------------------------------------------------------------------------------------------------------------------- | -------------------------------- |
| `void event_init(event_t *event)`                                                                                    | 初始化事件标志组                 |
| `int32_t event_wait(event_t *event, uint32_t wait_flags, uint8_t mode, uint32_t timeout_ms, uint32_t *recved_flags)` | 等待事件，支持 OR/AND 模式       |
| `int32_t event_set(event_t *event, uint32_t set_flags)`                                                              | 设置事件标志，唤醒满足条件的线程 |
| `int32_t event_clear(event_t *event, uint32_t clear_flags)`                                                          | 清除事件标志位                   |

```c
// 示例：等待多个事件
event_t evt;
event_init(&evt);

// OR 模式：任意一个事件触发即返回
uint32_t recved;
event_wait(&evt, 0x03, 0, WAIT_FOREVER, &recved);

// AND 模式：所有事件都触发才返回
event_wait(&evt, 0x03, 1, WAIT_FOREVER, &recved);

// 设置事件
event_set(&evt, 0x01);
```

## 六、STM32 移植与内核功能验证

### 6.1 硬件平台

| 项目     | 值                         |
| -------- | -------------------------- |
| 芯片     | STM32F103CBT6              |
| 内核     | ARM Cortex-M3              |
| 主频     | 72 MHz (PLL, HSE 8MHz * 9) |
| Flash    | 128 KB                     |
| SRAM     | 20 KB                      |
| 编译器   | arm-none-eabi-gcc (GCC)    |
| 系统节拍 | 1000 Hz (1ms)              |

### 6.2 移植层文件

| 文件                                                                                        | 职责                                                  |
| ------------------------------------------------------------------------------------------- | ----------------------------------------------------- |
| [cpuport.c](file:///d:/STM32_project/rtos_kernel/RTOS/mculib/cortex-m/cpuport.c)               | 线程栈帧初始化、PendSV 触发辅助函数                   |
| [context_gcc.s](file:///d:/STM32_project/rtos_kernel/RTOS/mculib/cortex-m/context_gcc.s)       | PendSV_Handler、SVC_Handler、interrupt_disable/enable |
| [board.c](file:///d:/STM32_project/rtos_kernel/RTOS/mculib/cortex-m/stm32f103cbt6/board.c)     | 系统时钟配置、HAL 初始化、SysTick 注册                |
| [startup.s](file:///d:/STM32_project/rtos_kernel/RTOS/mculib/cortex-m/stm32f103cbt6/startup.s) | 向量表、复位入口、初始 MSP                            |
| [link.ld](file:///d:/STM32_project/rtos_kernel/RTOS/mculib/cortex-m/stm32f103cbt6/link.ld)     | 链接脚本（FLASH/SRAM 段布局）                         |

### 6.3 核心 API 实现

#### 6.3.1 开关中断与嵌套保护

```c
// interrupt_disable: 关中断，返回当前 PRIMASK 状态
interrupt_disable:
    MRS     R0, PRIMASK    // 读取当前 PRIMASK 到 R0
    CPSID   I              // 关中断
    BX      LR

// interrupt_enable: 恢复之前保存的 PRIMASK 状态
interrupt_enable:
    MSR     PRIMASK, R0    // 恢复 PRIMASK
    BX      LR
```

**嵌套保护原理**：

- Cortex-M 通过 `PRIMASK` 寄存器控制中断开关（1=关中断，0=开中断）
- `interrupt_disable()` 先读取当前 `PRIMASK` 值再关中断，返回该值
- `interrupt_enable()` 接收之前保存的值并写回 `PRIMASK`
- 嵌套调用时，每次 `interrupt_disable()` 都会保存当前状态，只有最外层调用返回的状态值才会真正恢复中断
- 这种设计保证了临界区的正确嵌套：内层关中断不会影响外层的恢复操作

#### 6.3.2 首次启动线程 (SVC)

```asm
// context_gcc.s
start_first_thread:
    cmp r0, #0        // 检查参数是否为 NULL
    beq 1f
    svc 0             // 触发 SVC 异常
1:
    bx lr

SVC_Handler:
    bl port_load_sp          // 从 to->tcb.sp 加载栈指针到 r0
    ldmia r0!, {r4-r11}      // 恢复 R4-R11
    msr psp, r0              // 设置 PSP 指向异常帧位置
    ldr r0, =0xFFFFFFFD      // EXC_RETURN: 返回线程模式，使用 PSP
    bx r0                    // 异常返回，硬件自动弹出 xPSR..R0 并跳转到 PC
```

**工作流程**：

1. 内核调用 `start_first_thread()` 触发 `SVC` 异常
2. 进入 `SVC_Handler`，从首个线程的 `tcb.sp` 加载栈指针
3. 恢复 R4-R11 寄存器，设置 PSP
4. 使用 `EXC_RETURN` (0xFFFFFFFD) 返回线程模式，硬件自动弹出初始栈帧中的 xPSR、PC 等寄存器
5. 线程开始执行入口函数

#### 6.3.3 PendSV 上下文切换

```c
// cpuport.c 中触发 PendSV
void context_switch(thread_t *from, thread_t *to) {
    port_switch_from = from;
    port_switch_to = to;
    SCB_ICSR = SCB_ICSR_PENDSVSET;  // 触发 PendSV
    __asm volatile ("dsb\n\t" ::: "memory");
    __asm volatile ("isb\n\t" ::: "memory");
}
```

**PendSV_Handler 实现**：

```asm
PendSV_Handler:
    CPSID   I                   // 禁止中断
    push {lr}                   // 保存 EXC_RETURN 到 MSP

    mrs r0, psp                 // 读取当前 PSP
    stmdb r0!, {r4-r11}         // 保存 R4-R11 到线程栈

    // 保存旧线程的 SP
    mov r1, r0
    mov r0, r2                  // r0 = port_switch_from
    bl port_store_sp

    // 加载新线程的 SP
    ldr r2, [r3]                // r2 = port_switch_to
    mov r0, r2
    bl port_load_sp             // r0 = new_sp

    ldmia r0!, {r4-r11}         // 恢复 R4-R11
    msr psp, r0                 // 更新 PSP

    pop {lr}
    CPSIE   I                   // 允许中断
    bx lr                       // 异常返回，硬件弹出 xPSR..R0
```

**工作流程**：

1. 调度器调用 `context_switch()` 记录 `from`/`to` 并触发 PendSV
2. PendSV 以**最低异常优先级**运行，确保所有中断处理完成后才执行
3. 保存旧线程的 R4-R11 和 PSP 到 `from->tcb.sp`
4. 从 `to->tcb.sp` 加载新线程的 SP，恢复 R4-R11
5. 更新 PSP，通过异常返回切换到新线程

**优先级配置**：

- PendSV 配置为**最低优先级**，确保所有中断处理完成后才执行上下文切换
- SysTick 配置为低优先级（高于 PendSV）
- 外设中断可配置为更高优先级

### 6.4 SysTick 节拍源

在 [board.c](file:///d:/STM32_project/rtos_kernel/RTOS/mculib/cortex-m/stm32f103cbt6/board.c#L48-L72) 中重定义 `HAL_InitTick()`：

```c
HAL_StatusTypeDef HAL_InitTick(uint32_t TickPriority) {
    uint32_t reload = SystemCoreClock / CONFIG_TICK_HZ;  // 72000000 / 1000 = 72000
    HAL_SYSTICK_Config(reload);
    HAL_NVIC_SetPriority(SysTick_IRQn, TickPriority, 0U);
}
```

### 6.5 板级初始化

`board_init()` 执行顺序：

1. `SystemClock_Config()`：配置 HSE + PLL → 72 MHz
2. `HAL_Init()`：初始化 HAL 库（同时调用 `HAL_InitTick()` 配置 SysTick）
3. `uart1_init()`：初始化 UART1 用于控制台输出

### 6.6 RTOS 功能验证与测试

在 STM32 平台上，通过 `main.c` 中的测试函数（`test1`、`test2`...）对 RTOS 各项功能进行验证和测试。

**测试覆盖范围**：

- **线程调度**：优先级调度、时间片轮转、抢占机制
- **同步机制**：信号量、互斥锁（含优先级继承验证）
- **通信机制**：消息队列收发、事件标志组 OR/AND 模式
- **中断管理**：中断嵌套、中断与线程间 IPC 交互
- **延时功能**：线程延时、超时唤醒

**测试结果**：

测试截图和日志保存在 `test_result/` 目录下，包含各测试用例的实际运行输出。

> **注意**：此部分测试仍在进行中，后续会持续补充更多测试用例和验证结果。

---

## 七、移植指南

### 7.1 移植步骤

```
1. 在 mculib/ 下创建新架构目录 (如 mculib/risc-v/)
2. 实现 cpuport.h 声明的所有接口
3. 提供启动文件 (startup) 和链接脚本 (linker)
4. 创建板级目录并实现 board_init()
5. 配置 CMakeLists.txt 添加新架构源文件
```

### 7.2 Port 层 API 清单

定义在 [cpuport.h](file:///d:/STM32_project/rtos_kernel/RTOS/include/cpuport.h)：

| 函数                         | 签名                                                            | 说明                       |
| ---------------------------- | --------------------------------------------------------------- | -------------------------- |
| `interrupt_disable`        | `uint8_t interrupt_disable(void)`                             | 关中断，返回可恢复的状态值 |
| `interrupt_enable`         | `void interrupt_enable(uint8_t level)`                        | 恢复中断状态               |
| `port_stack_init`          | `bool port_stack_init(thread_t *, void *, uint32_t, void *)`  | 构造线程初始栈帧           |
| `start_first_thread`       | `void start_first_thread(thread_t *to)`                       | 首次启动调度               |
| `context_switch`           | `void context_switch(thread_t *from, thread_t *to)`           | 线程上下文切换             |
| `context_switch_interrupt` | `void context_switch_interrupt(thread_t *from, thread_t *to)` | 中断中发起切换             |
| `board_init`               | `void board_init(void)`                                       | 板级初始化                 |

### 7.3 移植检查清单

- [ ] **工具链**：交叉编译器可用，支持目标架构汇编
- [ ] **向量表**：提供复位入口、异常向量表、初始 MSP
- [ ] **链接脚本**：FLASH/SRAM 段正确放置，stack/heap 配置合理
- [ ] **Port API**：实现 `cpuport.h` 中所有声明，签名与语义一致
- [ ] **Tick 源**：配置系统定时器，在 tick 中断中调用 `systick_handler()`
- [ ] **栈对齐**：初始 SP 满足 ABI 对齐要求（Cortex-M 要求 8 字节）
- [ ] **原子性**：`interrupt_disable/enable` 正确保护临界区
- [ ] **调试输出**：提供 UART 或 semihosting 用于早期调试

---

## 八、构建方法

### 8.1 环境要求

- CMake >= 3.22
- arm-none-eabi-gcc 工具链
- GNU Make 或 Ninja

### 8.2 构建命令

```bash
# 使用 CMake 预设（推荐）
cmake --preset default
cmake --build --preset default

# 或手动配置
cmake -S . -B build -G "MinGW Makefiles" \
  -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/arm-none-eabi-gcc.cmake
cmake --build build
```

### 8.3 构建产物

| 文件                              | 说明            |
| --------------------------------- | --------------- |
| `build/librtos.a`               | RTOS 内核静态库 |
| `stm32f103cbt6/build/stm32.elf` | 最终可执行文件  |
| `stm32f103cbt6/build/stm32.hex` | Intel HEX 格式  |
| `stm32f103cbt6/build/stm32.map` | 链接映射文件    |

---

## 九、配置选项

定义在 [config.h](file:///d:/STM32_project/rtos_kernel/RTOS/include/config.h)：

| 宏                              | 默认值 | 说明                        |
| ------------------------------- | ------ | --------------------------- |
| `DEBUG`                       | 启用   | 启用 ASSERT 断言检查        |
| `CONFIG_MAX_THREADS`          | 16     | 最大线程数量                |
| `CONFIG_MAX_PRIORITIES`       | 8      | 优先级数量 (0~7)            |
| `CONFIG_TICK_HZ`              | 1000   | 系统节拍频率 (Hz)           |
| `CONFIG_SOFT_TIMERS`          | 未启用 | 软件定时器支持              |
| `CONFIG_READY_BITMAP_USE_CLZ` | 未启用 | 使用 CLZ 指令查找最高优先级 |
| `MAIN_THREAD_STACK_SIZE`      | 1024   | 主线程栈大小 (字节)         |

---

## 十、使用示例

### 10.1 创建线程

```c
static thread_t my_thread;
static uint8_t my_stack[512];

void my_task(void *arg) {
    while (1) {
        // 业务逻辑
        thread_delay(100);  // 延时 100ms
    }
}

// 初始化
thread_init(&my_thread, "my_task", my_task, NULL, 3, my_stack, 512);
```

### 10.2 使用信号量

```c
static sem_t my_sem;

// 初始化
sem_init(&my_sem, 0);  // 初始计数为 0

// 线程 A：等待信号量
sem_take(&my_sem, WAIT_FOREVER);

// 线程 B：释放信号量
sem_release(&my_sem);
```

### 10.3 使用消息队列

```c
static mq_t my_mq;
static uint8_t msg_pool[10 * sizeof(uint32_t)];  // 10 条消息

// 初始化
mq_init(&my_mq, msg_pool, sizeof(uint32_t), 10);

// 发送
uint32_t data = 42;
mq_send(&my_mq, &data, WAIT_FOREVER);

// 接收
uint32_t recv_data;
mq_recv(&my_mq, &recv_data, WAIT_FOREVER);
```

### 10.4 使用事件标志组

```c
static event_t my_event;

// 初始化
event_init(&my_event);

// 等待任意事件位
uint32_t recved;
event_wait(&my_event, 0x03, 0, WAIT_FOREVER, &recved);  // OR 模式

// 等待所有事件位
event_wait(&my_event, 0x03, 1, WAIT_FOREVER, &recved);  // AND 模式

// 设置事件
event_set(&my_event, 0x01);
```

---

## 十一、许可证

本项目为个人学习研究用途。
