/**
 * @file     fira_niq_simple.c
 * @brief    Simplified FIRA NIQ with debug UART output
 */

#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include "HAL_error.h"
#include "common_fira.h"
#include "deca_error.h"
#include "HAL_watchdog.h"
#include "uwbmac/uwbmac.h"
#include "fira_niq.h"
#include "qmalloc.h"
#include "qirq.h"
#include "uwb_utils.h"
#include "qlog.h"
#include "uwb_convert.h"
#include "llhw.h"
#include "qplatform.h"

/* Simple serial output using existing debug interface */
static void send_ranging_data_serial(int distance_cm, int rssi, int status)
{
    // Simple format that will appear in debug output
    QLOGI("RANGING: DIST=%dcm RSSI=%d STATUS=%d", distance_cm, rssi, status);
    
    // Alternative format for easier parsing
    QLOGI("R:%d,S:%d,P:%d", distance_cm, rssi, status);
}

/* Basic initialization stub */
static bool serial_init(void)
{
    QLOGI("=== SERIAL OUTPUT READY ===");
    QLOGI("Connect to debug UART to see ranging data");
    send_ranging_data_serial(999, -50, 0); // Test message
    return true;
}

/* Test function for the QANI system */
void test_serial_output(void)
{
    serial_init();
    
    // Send some test data
    for(int i = 0; i < 5; i++) {
        send_ranging_data_serial(100 + i*10, -40 - i, i % 2);
        // Small delay between messages
        for(volatile int j = 0; j < 100000; j++);
    }
}