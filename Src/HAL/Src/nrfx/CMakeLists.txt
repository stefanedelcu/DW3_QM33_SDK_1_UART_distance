# SPDX-FileCopyrightText: Copyright (c) 2025 Qorvo US, Inc.
# SPDX-License-Identifier: LicenseRef-QORVO-2

set(NRFX_DIR ../nrfx)

add_library(
  HAL ${NRFX_DIR}/HAL_crypto.c ${NRFX_DIR}/HAL_watchdog.c ${NRFX_DIR}/HAL_uart.c
      ${NRFX_DIR}/HAL_error.c ${NRFX_DIR}/HAL_usb.c ${NRFX_DIR}/HAL_cpu.c
)

target_include_directories(HAL PUBLIC ../../Inc)
target_include_directories(HAL PUBLIC ../../../Boards/Src/${MY_BOARD}/Common)
target_include_directories(HAL PUBLIC
  /Users/stefannedelcu/Documents/DW3_QM33_SDK_1/SDK/Firmware/DW3_QM33_SDK_1.1.1/SDK_BSP/Nordic/SDK_17_1_0/integration/nrfx
  /Users/stefannedelcu/Documents/DW3_QM33_SDK_1/SDK/Firmware/DW3_QM33_SDK_1.1.1/SDK_BSP/Nordic/SDK_17_1_0/integration/nrfx/legacy
  /Users/stefannedelcu/Documents/DW3_QM33_SDK_1/SDK/Firmware/DW3_QM33_SDK_1.1.1/SDK_BSP/Nordic/SDK_17_1_0/modules/nrfx/drivers/include
  /Users/stefannedelcu/Documents/DW3_QM33_SDK_1/SDK/Firmware/DW3_QM33_SDK_1.1.1/SDK_BSP/Nordic/SDK_17_1_0/modules/nrfx
  /Users/stefannedelcu/Documents/DW3_QM33_SDK_1/SDK/Firmware/DW3_QM33_SDK_1.1.1/SDK_BSP/Nordic/SDK_17_1_0/modules/nrfx/mdk
  /Users/stefannedelcu/Documents/DW3_QM33_SDK_1/SDK/Firmware/DW3_QM33_SDK_1.1.1/SDK_BSP/Nordic/SDK_17_1_0/components/toolchain/cmsis/include
  /Users/stefannedelcu/Documents/DW3_QM33_SDK_1/SDK/Firmware/DW3_QM33_SDK_1.1.1/SDK_BSP/Nordic/SDK_17_1_0/modules/nrfx/templates
  /Users/stefannedelcu/Documents/DW3_QM33_SDK_1/SDK/Firmware/DW3_QM33_SDK_1.1.1/SDK_BSP/Nordic/SDK_17_1_0/modules/nrfx/templates/nRF52840
  /Users/stefannedelcu/Documents/DW3_QM33_SDK_1/SDK/Firmware/DW3_QM33_SDK_1.1.1/SDK_BSP/Nordic/SDK_17_1_0/components/libraries/util
  /Users/stefannedelcu/Documents/DW3_QM33_SDK_1/SDK/Firmware/DW3_QM33_SDK_1.1.1/SDK_BSP/Nordic/SDK_17_1_0/components/libraries/log
  /Users/stefannedelcu/Documents/DW3_QM33_SDK_1/SDK/Firmware/DW3_QM33_SDK_1.1.1/SDK_BSP/Nordic/SDK_17_1_0/components/softdevice/s113/headers
)

target_compile_definitions(HAL PUBLIC
  NRF52833_XXAA
  NRFX_COREDEP_DELAY_US_LOOP_CYCLES=3
  NRFX_POWER_ENABLED=0
  NRFX_CLOCK_ENABLED=1
  NRFX_IRQ_PRIORITY_SET_ENABLED=1
)

target_compile_options(HAL PRIVATE
  -Wno-unused-but-set-variable
  -Wno-error
  -Wno-implicit-function-declaration
  -Wno-unused-function
)

target_link_libraries(HAL UWB SDK OSAL Helpers Interface)

# Add used dw driver
if(USE_DRV_DW3000 EQUAL 1)
  target_compile_definitions(HAL PUBLIC USE_DRV_DW3000)
endif()

if(USE_DRV_DW3720 EQUAL 1)
  target_compile_definitions(HAL PUBLIC USE_DRV_DW3720)
endif()

math(EXPR NB_DW_DRIVERS "${USE_DRV_DW3000} + ${USE_DRV_DW3720}")

if(NB_DW_DRIVERS EQUAL 0)
  message(FATAL_ERROR "At least one dw driver should be defined.")
else()
  math(EXPR NB_DW_DRIVERS "${USE_DRV_DW3000}+${USE_DRV_DW3720}")
  add_definitions(-DNB_DW_DRIVERS=${NB_DW_DRIVERS})
endif()

install(
  TARGETS HAL
  OPTIONAL
  EXPORT HAL-config
  ARCHIVE DESTINATION lib/${CMAKE_LIBRARY_ARCHITECTURE}/HAL
          FILE_SET HEADERS
          DESTINATION include/HAL
)

install(EXPORT HAL-config DESTINATION lib/${CMAKE_LIBRARY_ARCHITECTURE}/HAL/cmake)
