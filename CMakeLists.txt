cmake_minimum_required(VERSION 3.22)

project(stm32_project LANGUAGES C ASM)

# -- 配置 ------------------------------------------------------------------
# 最终产物输出目录（默认放到 stm32f103cbt6/build）
set(STM32_OUT_DIR ${CMAKE_SOURCE_DIR}/stm32f103cbt6/build)
file(MAKE_DIRECTORY ${STM32_OUT_DIR})

# MCU / 工具链默认选项（可被 toolchain file 或命令行覆盖）
set(MCU_CPU "cortex-m3")

set(MCU_FLAGS -mcpu=${MCU_CPU} -mthumb -ffunction-sections -fdata-sections -Og -g --specs=nano.specs)

# MCU 设备宏与 HAL 配置宏（确保 HAL/CMSIS 正确启用设备特性）
add_compile_definitions(STM32F103xB USE_HAL_DRIVER)

# 查找 objcopy（用于生成 .hex）
find_program(ARM_OBJCOPY arm-none-eabi-objcopy HINTS ENV PATH)
if(NOT ARM_OBJCOPY)
	find_program(ARM_OBJCOPY objcopy HINTS ENV PATH)
endif()


# -- 源文件收集 ------------------------------------------------------------
# RTOS 核心源（构建为静态库）
file(GLOB_RECURSE RTOS_SRCS CONFIGURE_DEPENDS
	"${CMAKE_SOURCE_DIR}/RTOS/src/*.c"
)

add_library(rtos STATIC ${RTOS_SRCS})
target_include_directories(rtos PUBLIC
	${CMAKE_SOURCE_DIR}/RTOS/include
)
target_compile_options(rtos PRIVATE ${MCU_FLAGS})

# MCU 平台移植层和启动文件（Cortex-M cpuport + board/startup）
set(CPUPORT_C ${CMAKE_SOURCE_DIR}/RTOS/mculib/cortex-m/cpuport.c)
set(BOARD_C  ${CMAKE_SOURCE_DIR}/RTOS/mculib/cortex-m/stm32f103cbt6/board.c)
set(STARTUP_S ${CMAKE_SOURCE_DIR}/RTOS/mculib/cortex-m/stm32f103cbt6/startup.s)
set(LINKER_SCRIPT ${CMAKE_SOURCE_DIR}/RTOS/mculib/cortex-m/stm32f103cbt6/link.ld)
set(CONTEXT_GCC_S ${CMAKE_SOURCE_DIR}/RTOS/mculib/cortex-m/context_gcc.s)
set(FAULT_HANDLERS_C ${CMAKE_SOURCE_DIR}/RTOS/mculib/cortex-m/stm32f103cbt6/fault_handlers_direct.c)


# 应用和 BSP 源
file(GLOB_RECURSE APP_SRCS CONFIGURE_DEPENDS
	"${CMAKE_SOURCE_DIR}/stm32f103cbt6/application/*.c"
)
file(GLOB_RECURSE BSP_DRIVERS CONFIGURE_DEPENDS
	"${CMAKE_SOURCE_DIR}/stm32f103cbt6/application/drivers/*.c"
)

# STM32 HAL 和 CMSIS 源（将 HAL 和 CMSIS 必要的驱动加入构建）
file(GLOB_RECURSE HAL_SRCS CONFIGURE_DEPENDS
	"${CMAKE_SOURCE_DIR}/stm32f103cbt6/Drivers/STM32F1xx_HAL_Driver/Src/*.c"
)
 # 排除 HAL 中的 template 文件（例如 *_template.c 或路径中带 template 的文件）
 list(FILTER HAL_SRCS EXCLUDE REGEX ".*[Tt][Ee][Mm][Pp][Ll][Aa][Tt][Ee].*\\.c$")

 file(GLOB_RECURSE CMSIS_SRCS CONFIGURE_DEPENDS
	"D:/STM32_project/rtos_kernel/stm32f103cbt6/Drivers/CMSIS/Device/ST/STM32F1xx/Source/Templates/*.c"
)



# 合并最终要编译进 ELF 的源文件列表
set(STM32_SOURCES
	${CPUPORT_C}
	${BOARD_C}
	${STARTUP_S}
	${FAULT_HANDLERS_C}
    ${CONTEXT_GCC_S}
	${APP_SRCS}
	${BSP_DRIVERS}
	${HAL_SRCS}
	${CMSIS_SRCS}
)
list(FILTER STM32_SOURCES EXCLUDE REGEX "^$")

# -- 可执行目标（生成 stm32.elf）-----------------------------------------
# 使用 object 库并用自定义链接命令调用 arm-none-eabi-gcc 链接，绕过 CMake 在 Windows 下为原生可执行添加的主机链接选项
add_library(stm32_objs OBJECT ${STM32_SOURCES})

# 为了解决 Windows 下命令行长度和批处理语法问题，生成一个对象列表的响应文件（response file）。
# 使用 file(GENERATE) 在生成阶段创建 response 文件，内容由目标对象列表生成，每行一个对象路径。
file(GENERATE
	OUTPUT "${CMAKE_BINARY_DIR}/stm32_objects.rsp"
	CONTENT "$<JOIN:$<TARGET_OBJECTS:stm32_objs>,\n>"
)

# 包含目录：RTOS、MCU 平台、应用、HAL、CMSIS
target_include_directories(stm32_objs PRIVATE
		${CMAKE_SOURCE_DIR}/RTOS/include
		${CMAKE_SOURCE_DIR}/RTOS/mculib/cortex-m
		${CMAKE_SOURCE_DIR}/stm32f103cbt6/application
		${CMAKE_SOURCE_DIR}/stm32f103cbt6/application/drivers
		${CMAKE_SOURCE_DIR}/stm32f103cbt6/Drivers/STM32F1xx_HAL_Driver/Inc
		${CMAKE_SOURCE_DIR}/stm32f103cbt6/Drivers/CMSIS/Device/ST/STM32F1xx/Include
		${CMAKE_SOURCE_DIR}/stm32f103cbt6/Drivers/CMSIS/Include
)

target_compile_options(stm32_objs PRIVATE ${MCU_FLAGS})

# 链接命令：使用编译器驱动直接把对象和 rtos 静态库链接成 ELF，生成 map
set(ELF_FILE ${STM32_OUT_DIR}/stm32.elf)
add_custom_command(
	OUTPUT ${ELF_FILE}
		# 使用响应文件避免在 Windows 下生成包含分号(;)或重定向符号的批处理命令
		COMMAND ${CMAKE_C_COMPILER} ${MCU_FLAGS} @${CMAKE_BINARY_DIR}/stm32_objects.rsp $<TARGET_FILE:rtos> -Wl,-T${LINKER_SCRIPT} -Wl,--gc-sections -Wl,-Map=${STM32_OUT_DIR}/stm32.map -o ${ELF_FILE}
	# 依赖具体的目标对象列表，这样当对象文件改变时会触发重新链接
	DEPENDS $<TARGET_OBJECTS:stm32_objs> rtos ${CMAKE_BINARY_DIR}/stm32_objects.rsp
	WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
	COMMENT "链接生成 ${ELF_FILE}"
)

# 如果找到 objcopy，则把生成 hex 的命令也声明为有输出的 custom command，
# 使得 hex (= OUTPUT) 依赖于 ELF，当 ELF 未改变时不会重新生成 hex。
if(ARM_OBJCOPY)
	set(HEX_FILE ${STM32_OUT_DIR}/stm32.hex)
	add_custom_command(
		OUTPUT ${HEX_FILE}
		COMMAND ${ARM_OBJCOPY} -O ihex ${ELF_FILE} ${HEX_FILE}
		DEPENDS ${ELF_FILE}
		COMMENT "生成 ${HEX_FILE}"
	)
	# stm32 目标同时依赖 ELF 和 HEX，这样：
	# - 生成 ELF 的规则仅在需要时执行
	# - 生成 HEX 的规则仅在 ELF 变化时执行
	add_custom_target(stm32 ALL DEPENDS ${ELF_FILE} ${HEX_FILE})
else()
	add_custom_target(stm32 ALL DEPENDS ${ELF_FILE})
	message(WARNING "未找到 arm-none-eabi-objcopy；不会自动生成 .hex，请手动生成或将 objcopy 加入 PATH。")
endif()

# 注意：自定义目标 stm32 现在会生成 ELF；若需要直接调用 stm32.elf 名称，可用 ${ELF_FILE}

# -- 辅助目标（便于开发）-----------------------------------------------
add_custom_target(print-info
	COMMAND ${CMAKE_COMMAND} -E echo "STM32_OUT_DIR=${STM32_OUT_DIR}"
	COMMENT "打印配置信息"
)

# CMakeLists 结束
