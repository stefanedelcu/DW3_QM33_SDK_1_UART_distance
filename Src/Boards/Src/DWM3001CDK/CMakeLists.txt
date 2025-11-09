# SPDX-FileCopyrightText: Copyright (c) 2025 Qorvo US, Inc.
# SPDX-License-Identifier: LicenseRef-QORVO-2

add_library(platform_l1)

target_sources(
  platform_l1 PUBLIC ${CMAKE_CURRENT_LIST_DIR}/platform_l1_config.c
                     ${CMAKE_CURRENT_LIST_DIR}/../Common/helper_platform_l1_config.c
)

target_include_directories(
  platform_l1 PUBLIC ${CMAKE_CURRENT_LIST_DIR}/../Common_OTP ${CMAKE_CURRENT_LIST_DIR}/../Common
)
target_compile_options(platform_l1 PRIVATE
  -Wno-unused-function
)

target_link_libraries(platform_l1 PUBLIC Helpers uwbstack_core)

install(TARGETS platform_l1 EXPORT platform_l1-config)
install(EXPORT platform_l1-config DESTINATION lib/${CMAKE_LIBRARY_ARCHITECTURE}/platform_l1/cmake)

if(USE_BOARD_LIB)
  add_library(Board ${CMAKE_CURRENT_LIST_DIR}/${MY_OS}/DWM3001CDK.c)

  target_include_directories(
    Board PUBLIC ${CMAKE_CURRENT_LIST_DIR}/Common ${CMAKE_CURRENT_LIST_DIR}/../../Inc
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

  target_compile_definitions(Board PUBLIC
    NRF52833_XXAA
    NRFX_COREDEP_DELAY_US_LOOP_CYCLES=3
    NRFX_POWER_ENABLED=0
    NRFX_CLOCK_ENABLED=1
    NRFX_IRQ_PRIORITY_SET_ENABLED=1
  )
  
  target_compile_options(Board PRIVATE
    -Wno-unused-but-set-variable
    -Wno-error
    -Wno-unused-function
  )

  target_link_libraries(Board app_common platform_l1 HAL)

  install(TARGETS Board EXPORT Board-config)
  install(EXPORT Board-config DESTINATION lib/${CMAKE_LIBRARY_ARCHITECTURE}/Board/cmake)
endif()
