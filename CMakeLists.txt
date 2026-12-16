cmake_minimum_required(VERSION 3.22)

project(sensor_node C ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

set(CMAKE_C_FLAGS_DEBUG   "-Og -g3")
set(CMAKE_C_FLAGS_RELEASE "-O2 -g")

# --- FreeRTOS kernel -------------------------------------------------------
# The kernel's CMake looks for a target named freertos_config that provides
# FreeRTOSConfig.h.
add_library(freertos_config INTERFACE)
target_include_directories(freertos_config SYSTEM INTERFACE
    ${CMAKE_SOURCE_DIR}/firmware/config)

set(FREERTOS_PORT GCC_ARM_CM4F CACHE STRING "FreeRTOS port")
set(FREERTOS_HEAP 4            CACHE STRING "FreeRTOS heap implementation")

include(FetchContent)
FetchContent_Declare(freertos_kernel
    GIT_REPOSITORY https://github.com/FreeRTOS/FreeRTOS-Kernel.git
    GIT_TAG        V11.2.0
    GIT_SHALLOW    TRUE
)
# Offline builds: -DFETCHCONTENT_SOURCE_DIR_FREERTOS_KERNEL=/path/to/FreeRTOS-Kernel
FetchContent_MakeAvailable(freertos_kernel)

# --- Firmware --------------------------------------------------------------
add_executable(sensor_node.elf
    firmware/startup/startup_stm32f407.c
    firmware/startup/system.c

    firmware/drivers/gpio.c
    firmware/drivers/uart.c
    firmware/drivers/i2c.c
    firmware/drivers/spi.c
    firmware/drivers/button.c

    firmware/devices/bmp180.c
    firmware/devices/max31855.c

    firmware/lib/mini_printf.c
    firmware/lib/pid.c

    firmware/app/main.c
    firmware/app/log.c
    firmware/app/sensor_task.c
    firmware/app/control_task.c
    firmware/app/heater_task.c
    firmware/app/telemetry_task.c
    firmware/app/cli_task.c
    firmware/app/freertos_hooks.c
)

target_include_directories(sensor_node.elf PRIVATE
    firmware/include
    firmware/config
    firmware/drivers
    firmware/devices
    firmware/lib
    firmware/app
)

target_compile_options(sensor_node.elf PRIVATE
    -Wall -Wextra -Wshadow -Wdouble-promotion -Wno-unused-parameter
)

target_link_libraries(sensor_node.elf PRIVATE freertos_kernel)

set(LINKER_SCRIPT ${CMAKE_SOURCE_DIR}/firmware/linker/STM32F407VG_FLASH.ld)
target_link_options(sensor_node.elf PRIVATE
    -T${LINKER_SCRIPT}
    -Wl,-Map=${CMAKE_CURRENT_BINARY_DIR}/sensor_node.map,--cref
    -Wl,--print-memory-usage
)
set_target_properties(sensor_node.elf PROPERTIES LINK_DEPENDS ${LINKER_SCRIPT})

add_custom_command(TARGET sensor_node.elf POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O binary sensor_node.elf sensor_node.bin
    COMMAND ${CMAKE_OBJCOPY} -O ihex   sensor_node.elf sensor_node.hex
    COMMAND ${CMAKE_SIZE} sensor_node.elf
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    COMMENT "Creating sensor_node.bin and sensor_node.hex"
)
