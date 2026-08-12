cmake_minimum_required(VERSION 3.22)
# Enable CMake support for ASM and C languages
enable_language(C ASM)
# AT32 WorkBench generated symbols (macros)
set(WK_Defines_Syms
    USE_STDPERIPH_DRIVER
    AT32F405RCT7_7
    $<$<CONFIG:Debug>:DEBUG>
)

# AT32 WorkBench generated include paths
set(WK_Include_Dirs
    ${CMAKE_SOURCE_DIR}/project/inc
    ${CMAKE_SOURCE_DIR}/libraries/drivers/inc
    ${CMAKE_SOURCE_DIR}/libraries/cmsis/cm4/core_support
    ${CMAKE_SOURCE_DIR}/libraries/cmsis/cm4/device_support
    ${CMAKE_SOURCE_DIR}/middlewares/usb_drivers/inc
    ${CMAKE_SOURCE_DIR}/middlewares/freertos/source/include
    ${CMAKE_SOURCE_DIR}/middlewares/freertos/source/portable/memmang
    ${CMAKE_SOURCE_DIR}/middlewares/freertos/source/portable/GCC/ARM_CM4F
)

# AT32 WorkBench generated application sources
set(WK_Application_Src
    ${CMAKE_SOURCE_DIR}/project/src/main.c
    ${CMAKE_SOURCE_DIR}/project/src/syscalls.c
    ${CMAKE_SOURCE_DIR}/project/src/sysmem.c
    ${CMAKE_SOURCE_DIR}/project/src/at32f402_405_wk_config.c
    ${CMAKE_SOURCE_DIR}/project/src/at32f402_405_int.c
    ${CMAKE_SOURCE_DIR}/project/src/wk_system.c
    ${CMAKE_SOURCE_DIR}/project/src/wk_exint.c
    ${CMAKE_SOURCE_DIR}/project/src/wk_spi.c
    ${CMAKE_SOURCE_DIR}/project/src/wk_usb.c
    ${CMAKE_SOURCE_DIR}/project/src/wk_gpio.c
    ${CMAKE_SOURCE_DIR}/project/src/wk_usart.c
    ${CMAKE_SOURCE_DIR}/startup_at32f402_405.s
    ${CMAKE_SOURCE_DIR}/project/src/usb_app.c
    ${CMAKE_SOURCE_DIR}/project/src/freertos_app.c
    ${CMAKE_SOURCE_DIR}/project/src/ina229.c
    ${CMAKE_SOURCE_DIR}/project/src/power_monitor.c
    ${CMAKE_SOURCE_DIR}/project/src/power_regulator.c
    ${CMAKE_SOURCE_DIR}/project/src/ph_hid.c
    ${CMAKE_SOURCE_DIR}/project/src/led.c
    ${CMAKE_SOURCE_DIR}/project/src/msgQueue.c
    ${CMAKE_SOURCE_DIR}/project/src/tps7a47.c
    ${CMAKE_SOURCE_DIR}/project/src/clockapp_if.c
    ${CMAKE_SOURCE_DIR}/project/src/clockapp_core.c
    ${CMAKE_SOURCE_DIR}/project/src/custom_hid_class.c
    ${CMAKE_SOURCE_DIR}/project/src/custom_hid_desc.c
)

# AT32 Drivers
set(AT32_Drivers_Src
    ${CMAKE_SOURCE_DIR}/libraries/cmsis/cm4/device_support/system_at32f402_405.c
    ${CMAKE_SOURCE_DIR}/libraries/drivers/src/at32f402_405_crm.c
    ${CMAKE_SOURCE_DIR}/libraries/drivers/src/at32f402_405_gpio.c
    ${CMAKE_SOURCE_DIR}/libraries/drivers/src/at32f402_405_usart.c
    ${CMAKE_SOURCE_DIR}/libraries/drivers/src/at32f402_405_pwc.c
    ${CMAKE_SOURCE_DIR}/libraries/drivers/src/at32f402_405_spi.c
    ${CMAKE_SOURCE_DIR}/libraries/drivers/src/at32f402_405_debug.c
    ${CMAKE_SOURCE_DIR}/libraries/drivers/src/at32f402_405_flash.c
    ${CMAKE_SOURCE_DIR}/libraries/drivers/src/at32f402_405_exint.c
    ${CMAKE_SOURCE_DIR}/libraries/drivers/src/at32f402_405_misc.c
    ${CMAKE_SOURCE_DIR}/libraries/drivers/src/at32f402_405_scfg.c
    ${CMAKE_SOURCE_DIR}/libraries/drivers/src/at32f402_405_usb.c
)

# Drivers Middlewares
set(FreeRTOS_Src
    ${CMAKE_SOURCE_DIR}/middlewares/freertos/source/croutine.c
    ${CMAKE_SOURCE_DIR}/middlewares/freertos/source/event_groups.c
    ${CMAKE_SOURCE_DIR}/middlewares/freertos/source/list.c
    ${CMAKE_SOURCE_DIR}/middlewares/freertos/source/queue.c
    ${CMAKE_SOURCE_DIR}/middlewares/freertos/source/tasks.c
    ${CMAKE_SOURCE_DIR}/middlewares/freertos/source/timers.c
    ${CMAKE_SOURCE_DIR}/middlewares/freertos/source/portable/GCC/ARM_CM4F/port.c
    ${CMAKE_SOURCE_DIR}/middlewares/freertos/source/portable/memmang/heap_4.c
    ${CMAKE_SOURCE_DIR}/middlewares/freertos/source/stream_buffer.c
)
set(USB_Driver_Src
    ${CMAKE_SOURCE_DIR}/middlewares/usb_drivers/src/usb_core.c
    ${CMAKE_SOURCE_DIR}/middlewares/usb_drivers/src/usbd_core.c
    ${CMAKE_SOURCE_DIR}/middlewares/usb_drivers/src/usbd_int.c
    ${CMAKE_SOURCE_DIR}/middlewares/usb_drivers/src/usbd_sdr.c
)

# Link directories setup
set(WK_LINK_DIRS

)

# Project static libraries
set(WK_LINK_LIBS
    AT32_Drivers
    FreeRTOS
    USB_Driver
)

# Interface library for includes and symbols
add_library(at32_workbench INTERFACE)
target_include_directories(at32_workbench INTERFACE ${WK_Include_Dirs})
target_compile_definitions(at32_workbench INTERFACE ${WK_Defines_Syms})

# Create AT32_Drivers static library
add_library(AT32_Drivers OBJECT)
target_sources(AT32_Drivers PRIVATE ${AT32_Drivers_Src})
target_link_libraries(AT32_Drivers PUBLIC at32_workbench)

# Create FreeRTOS static library
add_library(FreeRTOS OBJECT)
target_sources(FreeRTOS PRIVATE ${FreeRTOS_Src})
target_link_libraries(FreeRTOS PUBLIC at32_workbench)

# Create USB_Driver static library
add_library(USB_Driver OBJECT)
target_sources(USB_Driver PRIVATE ${USB_Driver_Src})
target_link_libraries(USB_Driver PUBLIC at32_workbench)

# Add AT32 WorkBench generated application sources to the project
target_sources(${CMAKE_PROJECT_NAME} PRIVATE ${WK_Application_Src})

# Link directories setup
target_link_directories(${CMAKE_PROJECT_NAME} PRIVATE ${WK_LINK_DIRS})

# Add libraries to the project
target_link_libraries(${CMAKE_PROJECT_NAME} ${WK_LINK_LIBS})

# Add the map file to the list of files to be removed with 'clean' target
set_target_properties(${CMAKE_PROJECT_NAME} PROPERTIES ADDITIONAL_CLEAN_FILES ${CMAKE_PROJECT_NAME}.map)

# Validate that AT32 WorkBench code is compatible with C standard
if((CMAKE_C_STANDARD EQUAL 90) OR (CMAKE_C_STANDARD EQUAL 99))
    message(ERROR "Generated code requires C11 or higher")
endif()
