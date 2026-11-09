# Set CROSS_COMPILE to an executable prefix, e.g. /opt/bin/arm-none-eabi-.
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES CROSS_COMPILE)
if(NOT DEFINED CROSS_COMPILE)
 message(FATAL_ERROR "Pass -DCROSS_COMPILE=/path/to/toolchain-prefix-")
endif()
set(CMAKE_C_COMPILER "${CROSS_COMPILE}gcc")
set(CMAKE_AR "${CROSS_COMPILE}ar")
set(CMAKE_RANLIB "${CROSS_COMPILE}ranlib")
# Supply target CPU/FPU/ABI flags through CMAKE_C_FLAGS. No architecture assumed.
