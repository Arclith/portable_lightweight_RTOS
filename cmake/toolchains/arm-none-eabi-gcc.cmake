set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)

set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

if(NOT DEFINED ARM_GCC_ROOT)
  set(ARM_GCC_ROOT "D:/download/env-windows/tools/gnu_gcc/arm_gcc/mingw/bin")
endif()

set(CMAKE_C_COMPILER "${ARM_GCC_ROOT}/arm-none-eabi-gcc.exe")
set(CMAKE_ASM_COMPILER "${ARM_GCC_ROOT}/arm-none-eabi-gcc.exe")
set(CMAKE_AR "${ARM_GCC_ROOT}/arm-none-eabi-ar.exe")
set(CMAKE_OBJCOPY "${ARM_GCC_ROOT}/arm-none-eabi-objcopy.exe")
set(CMAKE_SIZE "${ARM_GCC_ROOT}/arm-none-eabi-size.exe")

set(CMAKE_C_FLAGS_INIT "-ffunction-sections -fdata-sections")
set(CMAKE_EXE_LINKER_FLAGS_INIT "--specs=nosys.specs -Wl,--gc-sections")
