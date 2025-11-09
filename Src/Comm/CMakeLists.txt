# SPDX-FileCopyrightText: Copyright (c) 2025 Qorvo US, Inc.
# SPDX-License-Identifier: LicenseRef-QORVO-2

add_library(Interface Src/InterfUsb.c Src/i2c_ranging.c Src/gpio_test.c Src/i2c_direct_test.c Src/i2c_pin_test.c Src/i2c_direct_hw.c Src/i2c_comprehensive_test.c Src/i2c_pin_scanner.c Src/i2c_pin_diagnostics.c)

target_include_directories(Interface PUBLIC Inc)
target_link_libraries(Interface PUBLIC ProjectDefinition qosal)

install(TARGETS Interface EXPORT Interface-config)
install(EXPORT Interface-config DESTINATION lib/${CMAKE_LIBRARY_ARCHITECTURE}/Interface/cmake)
