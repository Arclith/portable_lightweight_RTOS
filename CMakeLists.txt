cmake_minimum_required(VERSION 3.16)

# 针对 arm-none-eabi 的交叉编译，避免 CMake 在 try_compile 阶段尝试链接宿主可执行文件（那会引入 Windows 系统库并导致失败）。
# 将 try-compile 设置为生成静态库以绕过此问题。
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

# 对裸机交叉编译使用通用的系统名称
set(CMAKE_SYSTEM_NAME Generic)

# 启用 C 和汇编语言（用于汇编启动文件 .s）
project(kernel_core C ASM)

# 使用 C11 标准编译内核代码
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# 定义 STM32F103xB 宏，供 HAL 库的 stm32f1xx.h 使用
add_compile_definitions(STM32F103xB)

# 确保为 Cortex-M3 交叉编译添加正确的硬件架构指令集
add_compile_options(-mcpu=cortex-m3 -mthumb -O2 -g)


# 架构目录与板级目录（均位于 mculib 下）
set(CPU_ARCH "cortex-m" CACHE STRING "mculib 下的 CPU 架构目录")
set(BSP_BOARD "stm32f103cbt6" CACHE STRING "mculib/<arch>/ 下的板级目录")

# 可覆盖的关键源文件路径：port / board / startup / linker
set(KERNEL_PORT_SOURCE "${CPU_ARCH}/cpuport.c" CACHE STRING "mculib 下的端口源码文件")
set(KERNEL_BSP_SOURCE "${CPU_ARCH}/${BSP_BOARD}/board.c" CACHE STRING "mculib 下的 BSP 源文件")
set(KERNEL_STARTUP_SOURCE "${CPU_ARCH}/${BSP_BOARD}/startup.s" CACHE STRING "mculib 下的启动文件")
set(KERNEL_LINKER_SCRIPT "${CPU_ARCH}/${BSP_BOARD}/link.ld" CACHE STRING "mculib 下的链接脚本")

# mculib 在 RTOS/ 子目录下
set(MCULIB_DIR "${CMAKE_CURRENT_SOURCE_DIR}/RTOS/mculib")

# 把相对路径转为绝对路径
set(KERNEL_PORT_SOURCE "${MCULIB_DIR}/${KERNEL_PORT_SOURCE}")
set(KERNEL_BSP_SOURCE  "${MCULIB_DIR}/${KERNEL_BSP_SOURCE}")
set(KERNEL_STARTUP_SOURCE "${MCULIB_DIR}/${KERNEL_STARTUP_SOURCE}")
set(KERNEL_LINKER_SCRIPT "${MCULIB_DIR}/${KERNEL_LINKER_SCRIPT}")

# 假定当前仓库包含目标架构的 port 实现（如 RTOS/mculib/cortex-m/cpuport.c），
# 不做跨架构回退。
if(NOT EXISTS "${KERNEL_PORT_SOURCE}")
    message(FATAL_ERROR "Cannot find port implementation: ${KERNEL_PORT_SOURCE}")
endif()

# 内核核心源码目录在 RTOS/src 子目录
set(KERNEL_CORE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/RTOS/src")

set(KERNEL_CORE_SOURCES
    ${KERNEL_CORE_DIR}/kservice.c
    ${KERNEL_CORE_DIR}/timer.c
    ${KERNEL_CORE_DIR}/irq.c
    ${KERNEL_CORE_DIR}/thread.c
    ${KERNEL_CORE_DIR}/scheduler.c
    ${KERNEL_CORE_DIR}/ipc.c
)

# 架构移植层源码
set(KERNEL_PORT_SOURCES
    ${KERNEL_PORT_SOURCE}
)

# 注意：port 源将在后续追加到 KERNEL_BSP_SOURCES（在 set(KERNEL_BSP_SOURCES) 之后），
# 避免被下面的 set() 清空。

# 如果架构目录下有汇编实现（例如 context_gcc.s），把它们也加入 port 源中
file(GLOB KERNEL_PORT_ASM_SRCS "${MCULIB_DIR}/${CPU_ARCH}/*.s")
if(KERNEL_PORT_ASM_SRCS)
    list(APPEND KERNEL_PORT_SOURCES ${KERNEL_PORT_ASM_SRCS})
    # 确保汇编器处理这些 .s 文件
    set_source_files_properties(${KERNEL_PORT_ASM_SRCS} PROPERTIES LANGUAGE ASM)
endif()

# 板级源码（可选：存在才加入）
set(KERNEL_BSP_SOURCES)
# 将架构移植层（port）源加入 BSP 源列表，使其编译进 libbsp.a
list(APPEND KERNEL_BSP_SOURCES ${KERNEL_PORT_SOURCES})
if(EXISTS "${KERNEL_BSP_SOURCE}")
    list(APPEND KERNEL_BSP_SOURCES ${KERNEL_BSP_SOURCE})
endif()

# 如果板级提供了启动文件，则加入到 BSP 源，以便被汇编并链接进最终镜像
if(EXISTS "${KERNEL_STARTUP_SOURCE}")
    list(APPEND KERNEL_BSP_SOURCES ${KERNEL_STARTUP_SOURCE})
    # 确保汇编器处理 .s 文件
    set_source_files_properties(${KERNEL_STARTUP_SOURCE} PROPERTIES LANGUAGE ASM)
endif()

# 如果用户放入了 STM32 HAL 驱动 (例如 stm32f103cbt6/Drivers/STM32F1xx_HAL_Driver)，
# 自动把其 Src 添加为 BSP 源，并把 Inc 加到 include path
set(BOARD_HAL_DIR "${CMAKE_CURRENT_SOURCE_DIR}/${BSP_BOARD}/Drivers/STM32F1xx_HAL_Driver")
if(EXISTS "${BOARD_HAL_DIR}/Src")
    file(GLOB HAL_DRIVER_SRCS "${BOARD_HAL_DIR}/Src/*.c")
    if(HAL_DRIVER_SRCS)
        # 移除包含 "template" 字样的冗余文件
        list(FILTER HAL_DRIVER_SRCS EXCLUDE REGEX ".*_template\\.c$")
    message(STATUS "在 ${BOARD_HAL_DIR}/Src 中找到 STM32 HAL 驱动源码，已添加到 BSP 源列表")
        list(APPEND KERNEL_BSP_SOURCES ${HAL_DRIVER_SRCS})
    # 将 HAL 的 Inc 目录暴露给内核构建，以便能找到 stm32f1xx_hal.h 之类的头文件
        list(APPEND KERNEL_BSP_INCLUDE_DIRS "${BOARD_HAL_DIR}/Inc")
    endif()
endif()

# 如果存在 Device CMSIS 的 system 实现（system_stm32f1xx.c），把它加入到 BSP 源中
set(DEVICE_CMSIS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/${BSP_BOARD}/Drivers/CMSIS/Device/ST/STM32F1xx/Source/Templates")
if(EXISTS "${DEVICE_CMSIS_DIR}")
    file(GLOB DEVICE_CMSIS_SRCS "${DEVICE_CMSIS_DIR}/*.c")
    if(DEVICE_CMSIS_SRCS)
    message(STATUS "在 ${DEVICE_CMSIS_DIR} 中找到 CMSIS 设备源码，已添加到 BSP 源列表")
        list(APPEND KERNEL_BSP_SOURCES ${DEVICE_CMSIS_SRCS})
    endif()
endif()

# 提前收集板级应用源（如存在），以便在创建 bsp 目标之前获得完整的 BSP/HAL/应用 源列表。
set(BOARD_APP_DIR "${CMAKE_CURRENT_SOURCE_DIR}/${BSP_BOARD}/application")
if(EXISTS "${BOARD_APP_DIR}")
    file(GLOB_RECURSE BOARD_APP_SRCS "${BOARD_APP_DIR}/*.c")
    if(BOARD_APP_SRCS)
    message(STATUS "在 ${BOARD_APP_DIR} 中找到板级应用源码，已添加到 BSP 源列表")
        list(APPEND KERNEL_BSP_SOURCES ${BOARD_APP_SRCS})
        list(APPEND KERNEL_BSP_INCLUDE_DIRS "${BOARD_APP_DIR}")
    endif()
endif()

# 生成内核静态库（只包含 RTOS core 与 port，BSP/HAL/应用不放入此静态库）
add_library(kernel_core STATIC
    ${KERNEL_CORE_SOURCES}
)

# 生成 BSP/HAL/应用的 OBJECT 库（用于后续链接成固件）
if(KERNEL_BSP_SOURCES)
    # 把 BSP/HAL/应用编译为一个静态库（libbsp.a），便于与 libkernel_core.a 一起链接
    add_library(bsp STATIC ${KERNEL_BSP_SOURCES})
    # 确保 port 源被明确加入 bsp 目标（处理之前 port 可能未被正确归档的情况）
    if(KERNEL_PORT_SOURCES)
        target_sources(bsp PRIVATE ${KERNEL_PORT_SOURCES})
    endif()
    # 把 BSP 的 include 路径暴露给 bsp 编译
    if(DEFINED KERNEL_BSP_INCLUDE_DIRS)
        target_include_directories(bsp PRIVATE ${KERNEL_BSP_INCLUDE_DIRS})
    endif()
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${BSP_BOARD}/application")
        target_include_directories(bsp PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/${BSP_BOARD}/application")
    # 使 application/drivers 可见，以便类似 "LED.h" 的头文件能够被解析
        target_include_directories(bsp PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/${BSP_BOARD}/application/drivers")
    endif()
    # 将常见的 Device/CMSIS/HAL 包含目录暴露给 BSP 构建
    target_include_directories(bsp PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/${BSP_BOARD}/Drivers/STM32F1xx_HAL_Driver/Inc"
        "${CMAKE_CURRENT_SOURCE_DIR}/${BSP_BOARD}/Drivers/CMSIS/Include"
        "${CMAKE_CURRENT_SOURCE_DIR}/${BSP_BOARD}/Drivers/CMSIS/Device/ST/STM32F1xx/Include"
        "${CMAKE_CURRENT_SOURCE_DIR}/${BSP_BOARD}/Drivers/CMSIS/Core/Include"
    )
    # 同时将内核的公共头文件和 mculib 路径暴露给 BSP 源
    target_include_directories(bsp PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/RTOS/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/RTOS/mculib"
    )
    # 确保汇编启动文件使用 ASM 语言属性（如果 startup.s 在列表中）
    if(EXISTS "${KERNEL_STARTUP_SOURCE}")
        set_source_files_properties(${KERNEL_STARTUP_SOURCE} PROPERTIES LANGUAGE ASM)
    endif()
endif()
# ---- 模块 A 构建输出位置 --------------------------------------
# 将模块 A（kernel_core）的编译产物放到板级的 build 目录
# 路径为：${CMAKE_SOURCE_DIR}/${BSP_BOARD}/build
set(MODULE_A_BUILD_DIR "${CMAKE_CURRENT_SOURCE_DIR}/${BSP_BOARD}/build")
file(MAKE_DIRECTORY "${MODULE_A_BUILD_DIR}")

# 设置默认输出位置：保留 kernel_core 的默认构建位置（build/ 下），
# 只把最终固件 / 可执行（例如 A）放到板级目录下的 build 子目录，
# 避免把静态库（libkernel_core.a）输出到板级目录，遵循 build-tree 约定。

# 如果存在 example 可执行，把其产物放到板级 build 目录，方便查看最终固件
# (已移除 example 目标相关的可选输出设置，简化为当前仓库只关注 kernel_core 与 bsp 构建)

# ------------------ 最终固件链接目标（stm32.elf） ------------------
# 把 kernel_core (libkernel_core.a) 与 bsp_objs（startup/board/hal/app 对象）链接成 stm32.elf
set(STM32_ELF_OUT "${CMAKE_CURRENT_SOURCE_DIR}/${BSP_BOARD}/build/stm32.elf")
set(STM32_MAP_OUT "${CMAKE_CURRENT_SOURCE_DIR}/${BSP_BOARD}/build/stm32.map")

if(TARGET bsp)
    add_custom_command(
        OUTPUT ${STM32_ELF_OUT} ${STM32_MAP_OUT}
    COMMAND ${CMAKE_C_COMPILER}
        -g
        -Wl,--start-group
        $<TARGET_FILE:kernel_core>
        $<TARGET_FILE:bsp>
        -Wl,--end-group
        -specs=nosys.specs
        -Wl,--gc-sections
        -Wl,-T${KERNEL_LINKER_SCRIPT}
        -Wl,-Map,${STM32_MAP_OUT}
        -o ${STM32_ELF_OUT}
        DEPENDS bsp kernel_core
    COMMENT "正在链接固件：${STM32_ELF_OUT}"
        VERBATIM
    )

    add_custom_target(stm32 ALL DEPENDS ${STM32_ELF_OUT})
else()
    message(STATUS "未找到 BSP/HAL/应用 源可用于链接 stm32.elf，已跳过 stm32 目标")
endif()

# 头文件可见性：
# - PUBLIC: 对外暴露的 API 头
# - PRIVATE: 仅库自身编译时使用
target_include_directories(kernel_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/RTOS/include
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/RTOS/src
        ${CMAKE_CURRENT_SOURCE_DIR}/RTOS/mculib
        ${CMAKE_CURRENT_SOURCE_DIR}/stm32f103cbt6/application  # 添加应用目录以包含 stm32f1xx_hal_conf.h
        ${CMAKE_CURRENT_SOURCE_DIR}/stm32f103cbt6/Device/ST/STM32F1xx/Include  # 添加 STM32F1xx Device 头文件路径 (包含 stm32f1xx.h)
        ${CMAKE_CURRENT_SOURCE_DIR}/stm32f103cbt6/Drivers/CMSIS/Device/ST/STM32F1xx/Include # 添加 新的 CMSIS Device 目录
        ${CMAKE_CURRENT_SOURCE_DIR}/stm32f103cbt6/Drivers/CMSIS/Include       # 添加 CMSIS Core 头文件路径
        ${CMAKE_CURRENT_SOURCE_DIR}/stm32f103cbt6/Drivers/CMSIS/Core/Include
)

# 如果探测到 BSP 提供额外的 include 目录（例如 STM32 HAL Inc），把它们加入
if(DEFINED KERNEL_BSP_INCLUDE_DIRS)
    target_include_directories(kernel_core PRIVATE ${KERNEL_BSP_INCLUDE_DIRS})
endif()

# 目标A (Target A) - 作为子模块独立构建，不加入默认的 `all` 构建目标


