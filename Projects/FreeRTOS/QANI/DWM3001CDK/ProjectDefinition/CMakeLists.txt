# SPDX-FileCopyrightText: Copyright (c) 2025 Qorvo US, Inc.
# SPDX-License-Identifier: LicenseRef-QORVO-2

add_library(ProjectDefinition
    ProjectName.c
    ../isr_hs.c
    /Users/stefannedelcu/Documents/DW3_QM33_SDK_1/SDK/Firmware/DW3_QM33_SDK_1.1.1/SDK_BSP/Nordic/SDK_17_1_0/modules/nrfx/drivers/src/nrfx_twi.c
)

target_compile_definitions(ProjectDefinition PUBLIC
    NRF52840_XXAA
    NRFX_COREDEP_DELAY_US_LOOP_CYCLES=3
    NRFX_POWER_ENABLED=0
)

target_compile_options(ProjectDefinition PRIVATE
    -Wno-unused-function
)

target_include_directories(
  ProjectDefinition PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
                           $<INSTALL_INTERFACE:include/ProjectDefinition>
                           /Users/stefannedelcu/Documents/DW3_QM33_SDK_1/SDK/Firmware/DW3_QM33_SDK_1.1.1/SDK_BSP/Nordic/SDK_17_1_0/modules/nrfx/drivers/include
                           /Users/stefannedelcu/Documents/DW3_QM33_SDK_1/SDK/Firmware/DW3_QM33_SDK_1.1.1/SDK_BSP/Nordic/SDK_17_1_0/modules/nrfx
                           /Users/stefannedelcu/Documents/DW3_QM33_SDK_1/SDK/Firmware/DW3_QM33_SDK_1.1.1/SDK_BSP/Nordic/SDK_17_1_0/modules/nrfx/templates
                           /Users/stefannedelcu/Documents/DW3_QM33_SDK_1/SDK/Firmware/DW3_QM33_SDK_1.1.1/SDK_BSP/Nordic/SDK_17_1_0/modules/nrfx/templates/nRF52840
                           /Users/stefannedelcu/Documents/DW3_QM33_SDK_1/SDK/Firmware/DW3_QM33_SDK_1.1.1/SDK_BSP/Nordic/SDK_17_1_0/modules/nrfx/mdk
                           /Users/stefannedelcu/Documents/DW3_QM33_SDK_1/SDK/Firmware/DW3_QM33_SDK_1.1.1/SDK_BSP/Nordic/SDK_17_1_0/components/toolchain/cmsis/include
)

install(TARGETS ProjectDefinition EXPORT ProjectDefinition-config)
install(EXPORT ProjectDefinition-config
        DESTINATION lib/${CMAKE_LIBRARY_ARCHITECTURE}/ProjectDefinition/cmake
)

include(uwb_stack_llhw.cmake)
