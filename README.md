# 可移植 RTOS 内核框架（分层版）

这个仓库按你最新结构调整为“**mculib 分层**”：`mculib` 下按架构组织移植实现与后续板级扩展。

## 分层目录

```text
rtos_kernel/
├─ CMakeLists.txt
├─ include/                  # 公共 API 与内核抽象接口
├─ src/                      # Kernel Core（平台无关）
├─ mculib/
│  ├─ cortex-m/
│  │  ├─ cpuport.c           # Cortex-M 默认 port 实现
│  │  └─ stm32f103cbt6/      # 架构下直接放板子目录
│  └─ RISC-V/
│     └─ cpuport.c           # RISC-V 默认 port 实现
├─ cmake/
│  └─ toolchains/            # 交叉编译工具链文件
├─ examples/
├─ tests/
└─ docs/
```

## 分层职责

- `src/`：调度、线程、定时、IPC 等内核核心逻辑（平台无关）
- `mculib/<arch>/`：架构相关移植实现（中断、上下文切换、空闲）
- `mculib/<arch>/<board>/`：同架构下直接放板级目录（无厂商中间层）

## CMake 可移植入口

- `CPU_ARCH`：架构目录，默认 `cortex-m`
- `BSP_BOARD`：板型目录，默认 `stm32f103cbt6`
- `KERNEL_PORT_SOURCE`：port 源文件（默认 `mculib/${CPU_ARCH}/cpuport.c`）
- `KERNEL_BSP_SOURCE`：板级源文件（默认 `mculib/${CPU_ARCH}/${BSP_BOARD}/board.c`，可选）
- `KERNEL_STARTUP_SOURCE`：启动文件（默认 `mculib/${CPU_ARCH}/${BSP_BOARD}/startup.s`）
- `KERNEL_LINKER_SCRIPT`：链接脚本（默认 `mculib/${CPU_ARCH}/${BSP_BOARD}/link.ld`）
- `KERNEL_ENABLE_TESTS`：控制是否编译 smoke test

示例（Ninja + arm-none-eabi）：

```powershell
cmake -S . -B build -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/arm-none-eabi-gcc.cmake
cmake --build build
```

## 后续上板建议

1. 在 `mculib/<arch>/` 下直接创建板子目录
2. 链接脚本与启动文件按你的项目约定放在该板型目录
3. 用 `KERNEL_BSP_SOURCE` 指向对应板级入口源文件
