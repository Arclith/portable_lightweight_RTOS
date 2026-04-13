# 分层架构（可移植）

## 层次

1. `src/`（Kernel Core）
   - 纯内核逻辑：调度、线程、定时、IPC
2. `cpu/` 或 `platform/port/`
   - CPU/编译器相关移植层
3. `platform/bsp/`
   - 板级初始化
4. `examples/` / `tests/`
   - 应用与验证

## 依赖方向

- Core -> Port（调用抽象接口）
- Core 不直接依赖 BSP 外设寄存器
- BSP 不应反向依赖 Scheduler 内部实现

## 移植建议

- 新芯片移植优先替换 `port` 与 `linker/startup`
- 核心算法尽量保持在 `src/` 不动
