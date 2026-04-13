/*
 * STM32F103CBT6 (Cortex-M3)
 * Flash: 128 KB @ 0x08000000
 * SRAM : 20  KB @ 0x20000000
 */

ENTRY(Reset_Handler)

/* 最小堆栈预留，可按项目需求调整 */
_Min_Heap_Size  = 0x400;  /* 1 KB */
_Min_Stack_Size = 0x400;  /* 1 KB */

MEMORY
{
	FLASH (rx)  : ORIGIN = 0x08000000, LENGTH = 128K
	RAM   (xrw) : ORIGIN = 0x20000000, LENGTH = 20K
}

/* 栈顶：给启动文件向量表第一项使用 */
_estack = ORIGIN(RAM) + LENGTH(RAM);

SECTIONS
{
	/* 中断向量表必须放在镜像开头 */
	.isr_vector :
	{
		. = ALIGN(4);
		KEEP(*(.isr_vector))
		. = ALIGN(4);
	} > FLASH

	.text :
	{
		. = ALIGN(4);
		*(.text)
		*(.text*)
		*(.glue_7)
		*(.glue_7t)
		*(.eh_frame)
		KEEP(*(.init))
		KEEP(*(.fini))
		. = ALIGN(4);
		_etext = .;
	} > FLASH

	.rodata :
	{
		. = ALIGN(4);
		*(.rodata)
		*(.rodata*)
		. = ALIGN(4);
	} > FLASH

	/* C/C++ 运行时初始化数组 */
	.preinit_array :
	{
		. = ALIGN(4);
		PROVIDE_HIDDEN(__preinit_array_start = .);
		KEEP(*(.preinit_array))
		PROVIDE_HIDDEN(__preinit_array_end = .);
		. = ALIGN(4);
	} > FLASH

	.init_array :
	{
		. = ALIGN(4);
		PROVIDE_HIDDEN(__init_array_start = .);
		KEEP(*(SORT(.init_array.*)))
		KEEP(*(.init_array))
		PROVIDE_HIDDEN(__init_array_end = .);
		. = ALIGN(4);
	} > FLASH

	.fini_array :
	{
		. = ALIGN(4);
		PROVIDE_HIDDEN(__fini_array_start = .);
		KEEP(*(SORT(.fini_array.*)))
		KEEP(*(.fini_array))
		PROVIDE_HIDDEN(__fini_array_end = .);
		. = ALIGN(4);
	} > FLASH

	/* 启动文件会用 _sidata 作为 .data 的 ROM 源地址 */
	_sidata = LOADADDR(.data);

	.data :
	{
		. = ALIGN(4);
		_sdata = .;
		*(.data)
		*(.data*)
		. = ALIGN(4);
		_edata = .;
	} > RAM AT > FLASH

	.bss (NOLOAD) :
	{
		. = ALIGN(4);
		_sbss = .;
		*(.bss)
		*(.bss*)
		*(COMMON)
		. = ALIGN(4);
		_ebss = .;
	} > RAM

	._user_heap_stack (NOLOAD) :
	{
		. = ALIGN(8);
		PROVIDE(end = .);
		PROVIDE(_end = .);

		. = . + _Min_Heap_Size;
		. = . + _Min_Stack_Size;
		. = ALIGN(8);
	} > RAM

	/* 异常回溯表（某些库会引用） */
	.ARM.exidx :
	{
		. = ALIGN(4);
		__exidx_start = .;
		*(.ARM.exidx*)
		__exidx_end = .;
		. = ALIGN(4);
	} > FLASH

	/* 丢弃无用标准库调试段（可选） */
	/DISCARD/ :
	{
		*(.note.GNU-stack)
	}
}

/* 运行期检查：RAM 必须放得下已分配区 + 最小堆栈 */
ASSERT(_ebss + _Min_Heap_Size + _Min_Stack_Size <= _estack, "RAM overflow: .bss + heap + stack exceed SRAM")
