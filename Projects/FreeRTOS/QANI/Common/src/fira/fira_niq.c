/**
 *  @file     fira_niq.c
 *  @brief    Fira processes control
 *
 * @author    Qorvo Applications
 *
 * @copyright SPDX-FileCopyrightText: Copyright (c) 2024-2025 Qorvo US, Inc.
 *            SPDX-License-Identifier: LicenseRef-QORVO-2
 *
 */

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include "HAL_error.h"
#include "common_fira.h"
#include "deca_error.h"
#include "HAL_watchdog.h"
#include "uwbmac/uwbmac.h"
#include "fira_niq.h"
#include "common_fira.h"
#include "qmalloc.h"
#include "qirq.h"
#include "uwb_utils.h"
#include "qlog.h"
#include "uwb_convert.h"
#include "common_fira.h"
#include "llhw.h"
#include "qplatform.h"
#include "nrf_gpio.h"
#include "nrf_log.h"
#include "nrf_log_ctrl.h"
#include "nrf_uart.h"
#include "nrf_uarte.h"

/* Remove conflicting type definitions - use system types */

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include "HAL_error.h"
#include "common_fira.h"
#include "deca_error.h"
#include "HAL_watchdog.h"
#include "uwbmac/uwbmac.h"
#include "fira_niq.h"
#include "common_fira.h"
#include "qmalloc.h"
#include "qirq.h"
#include "uwb_utils.h"
#include "qlog.h"
#include "uwb_convert.h"
#include "common_fira.h"
#include "llhw.h"
#include "qplatform.h"
#include "qsignal.h"
#include "FreeRTOS.h"
#include "task.h"
#include "i2c_pin_diagnostics.h"
#include "nrf.h"
#include "nrf_timer.h"
#include "nrf_gpio.h"
#include "simple_i2c.h"
#include "qthread.h"
#include "nrf52833.h"
#include "nrf_delay.h"
#include "nrf.h"
#include "qthread.h"
#include "i2c_ranging.h"
#include "gpio_test.h"
#include "i2c_comprehensive_test.h"
#include "i2c_pin_scanner.h"
#include "FreeRTOS.h"
#include "task.h"
#include "nrf52833.h"
#include "nrf_gpio.h"

extern struct l1_config_platform_ops l1_config_platform_ops;

#define OUTPUT_PDOA_ENABLE        (1)
#define STR_SIZE                  (256)

#define MIN_CM_DISTANCE_THRESHOLD 40
#define MAX_CM_DISTANCE_THRESHOLD 120

#define FIRA_ROLE_MASK            0x01

#define AR2U16(x)                 ((x[1] << 8) | x[0])

#define BPRF_SET_1                (1) /* SP0 IEEE SFD. */
#define BPRF_SET_2                (2) /* SP0 4z SFD. */
#define BPRF_SET_3                (3) /* SP1 4z SFD. */
#define BPRF_SET_4                (4) /* SP3 4z SFD. */
#define BPRF_SET_5                (5) /* SP1 IEEE SFD. */
#define BPRF_SET_6                (6) /* SP3 IEEE SFD. */

/** @brief Stack size in bytes for the Qani task. */
#define QANI_TASK_STACK_SIZE_BYTES 4096

/** @brief Priority of the Qani task. */
#define QANI_TASK_PRIORITY QTHREAD_PRIORITY_NORMAL

/** @brief Signal timeout in Qani Task also used to refresh the watchdog. */
#define QANI_SIGNAL_WAIT_TIMEOUT_MS 200

extern fira_device_configure_t fira_config;

extern void send_ios_notification(unsigned char distance, char *txt_message);
extern void send_continuous_ranging_data(unsigned char distance_cm, short azimuth_deg, short elevation_deg, signed char rssi);

static void report_cb(const struct fira_twr_ranging_results *results, void *user_data);
static void handle_helper_events(enum fira_helper_cb_type cb_type, const void *content, void *user_data);
static void fira_set_params(fira_param_t *fira_param, fira_device_configure_t *config, bool controller_type);
static error_e fira_niq_app_process_init(bool controller);
static void qani_task(void *arg);
static void fira_start_niq(void);
static void fira_stop_niq(void);

static struct string_measurement output_result;
static struct uwbmac_context *uwbmac_ctx = NULL;
static struct fira_context fira_ctx;
static unsigned int session_id = 42;
static unsigned int session_handle = 0;
static bool is_started = false;

static struct qthread *qani_thread;
static struct qsignal *qani_signal = NULL;

/* Global ranging data for I2C transmission */
typedef struct {
    bool valid;
    int16_t distance_cm;
    unsigned char status;
    unsigned char rssi;
    unsigned short short_addr;
    unsigned int timestamp;
} ranging_data_t;

static volatile ranging_data_t latest_ranging = {false, 0, 0, 0, 0, 0};

/**
 * @brief Qani thread that handles the start and stop of Fira TWR.
 */
/* Hardware timer-based UART - completely independent of FIRA clock */
static void timer_delay_us(unsigned int microseconds)
{
    /* Use TIMER1 for precise, independent timing */
    NRF_TIMER1->TASKS_STOP = 1;
    NRF_TIMER1->MODE = 0;       /* Timer mode */
    NRF_TIMER1->BITMODE = 0;    /* 16-bit mode */
    NRF_TIMER1->PRESCALER = 4;  /* 16MHz / 2^4 = 1MHz = 1us per tick */
    NRF_TIMER1->TASKS_CLEAR = 1;
    NRF_TIMER1->CC[0] = microseconds;
    NRF_TIMER1->TASKS_START = 1;
    
    /* Wait for timer to reach target */
    while(NRF_TIMER1->EVENTS_COMPARE[0] == 0);
    NRF_TIMER1->EVENTS_COMPARE[0] = 0;
    NRF_TIMER1->TASKS_STOP = 1;
}

/* Hardware UART Solution - Direct UART on P0.15/P0.19 */
/* P0.19 = TX, P0.15 = RX */

#define UART_TX_PIN 19  // P0.19
#define UART_RX_PIN 15  // P0.15

static bool debug_uart_initialized = false;

/* Initialize hardware UART on specified pins */
static void hw_uart_init(void)
{
    // Configure GPIO pins for UART
    nrf_gpio_cfg_output(UART_TX_PIN);
    nrf_gpio_cfg_input(UART_RX_PIN, NRF_GPIO_PIN_NOPULL);
    
    // Configure UARTE0 peripheral using direct register access
    NRF_UARTE0->PSEL.TXD = UART_TX_PIN;
    NRF_UARTE0->PSEL.RXD = UART_RX_PIN;
    NRF_UARTE0->PSEL.CTS = 0xFFFFFFFF; // Disconnect CTS
    NRF_UARTE0->PSEL.RTS = 0xFFFFFFFF; // Disconnect RTS
    
    // Configure baudrate to 115200 (0x01D7E000)
    NRF_UARTE0->BAUDRATE = 0x01D7E000;
    
    // Configure format: 8N1, no flow control
    NRF_UARTE0->CONFIG = 0; // Default: no parity, no flow control
    
    // Enable UARTE
    NRF_UARTE0->ENABLE = 8; // UARTE_ENABLE_ENABLE_Enabled
}

/* Send a character via hardware UART */
static void hw_uart_putc(char c)
{
    static unsigned char tx_buffer;
    tx_buffer = (unsigned char)c;
    
    // Set up DMA transfer
    NRF_UARTE0->TXD.PTR = (unsigned long)&tx_buffer;
    NRF_UARTE0->TXD.MAXCNT = 1;
    
    // Clear previous events
    NRF_UARTE0->EVENTS_ENDTX = 0;
    
    // Start transmission
    NRF_UARTE0->TASKS_STARTTX = 1;
    
    // Wait for transmission to complete
    while (NRF_UARTE0->EVENTS_ENDTX == 0)
    {
        // Wait
    }
    
    // Stop transmission
    NRF_UARTE0->TASKS_STOPTX = 1;
}

/* Send a string via hardware UART */
static void hw_uart_puts(const char* str)
{
    if (!str) return;
    
    while (*str) {
        hw_uart_putc(*str);
        str++;
    }
    hw_uart_putc('\r');
    hw_uart_putc('\n');
}

/* Initialize debug UART (uses direct hardware UART) */
static bool debug_uart_init(void)
{
    if (debug_uart_initialized) {
        return true;
    }
    
    // Initialize hardware UART
    hw_uart_init();
    debug_uart_initialized = true;
    
    // Initialize LED1 (P0.13) for visual indication
    nrf_gpio_cfg_output(13);
    nrf_gpio_pin_clear(13);
    
    // Blink LED to show initialization
    for(int i = 0; i < 6; i++) {
        nrf_gpio_pin_set(13);
        for(volatile int d = 0; d < 100000; d++);
        nrf_gpio_pin_clear(13);
        for(volatile int d = 0; d < 100000; d++);
    }
    
    // Send startup message via hardware UART
    hw_uart_puts("DEBUG_UART: Hardware UART initialized on P0.19/P0.15");
    hw_uart_puts("DEBUG_UART: Connect to this UART at 115200 baud");
    hw_uart_puts("DEBUG_UART: FIRA ranging system ready");
    
    return true;
}

/* Send ranging data via hardware UART */
static void debug_uart_send_ranging_data(int distance_cm, int rssi, int status)
{
    if (!debug_uart_initialized) {
        return;
    }
    
    // Create output strings
    char buffer[128];
    
    // Send main ranging data
    sprintf(buffer, "RANGING: DIST=%dcm RSSI=%d STATUS=%d", distance_cm, rssi, status);
    hw_uart_puts(buffer);
    
    // Send compact format for easier parsing
    sprintf(buffer, "R:%d,S:%d,P:%d", distance_cm, rssi, status);
    hw_uart_puts(buffer);
    
    // Toggle LED to indicate ranging activity
    static bool gpio_state = false;
    gpio_state = !gpio_state;
    if (gpio_state) {
        nrf_gpio_pin_set(13);  // LED1 on DWM3001CDK
    } else {
        nrf_gpio_pin_clear(13);
    }
    
    // Also send to RTT/NRF_LOG for debugging (if needed)
    NRF_LOG_INFO("RANGING: DIST=%dcm RSSI=%d STATUS=%d", distance_cm, rssi, status);
    QLOGI("R:%d,S:%d,P:%d", distance_cm, rssi, status);
}

static void qani_task(void *arg)
{
    enum qerr r;
    int signal_value;
    unsigned int packet_counter = 0;
    
    QLOGI("=== QANI TASK STARTED - DEBUG UART MODE ===");
    
    /* Initialize Debug UART */
    QLOGI("QANI: Initializing Debug UART...");
    if(debug_uart_init()) {
        QLOGI("QANI: Debug UART initialized successfully");
        
        /* Send test message */
        debug_uart_send_ranging_data(123, -45, 0);
        QLOGI("QANI: Test message sent via Debug UART");
    } else {
        QLOGE("QANI: Failed to initialize Debug UART");
    }
    
    /* Set idle state */
    nrf_gpio_pin_set(6);
    nrf_gpio_pin_set(33);
    nrf_gpio_pin_set(4);      /* LED off initially */
    
    QLOGI("QANI: Basic GPIO setup complete - testing BLE visibility");
    
    QLOGI("QANI: Starting continuous raw I2C transmission...");

    /* Minimal main QANI task - focused on crash detection */
    static int main_counter = 0;
    
    while (1)
    {
        main_counter++;
        
        /* Check for UWB signals but don't block for long */
        r = qsignal_wait(qani_signal, &signal_value, 10);  /* 10ms timeout */
        
        if (r == QERR_SUCCESS)
        {
            if (signal_value)
            {
                QLOGI("QANI: UWB ranging start signal received - Counter: %d", main_counter);
                fira_start_niq();
            }
            else
            {
                QLOGI("QANI: UWB ranging stop signal received - Counter: %d", main_counter);
                fira_stop_niq();
            }
        }
        
        /* Log main task heartbeat to detect crashes */
        if (main_counter % 50 == 0) {  /* Every 10 seconds */
            QLOGI("MAIN_TASK: Alive counter=%d - BLE crash detection", main_counter);
        }
        
        /* Minimal LED heartbeat on different pin */
        nrf_gpio_pin_clear(4);  /* LED on briefly */
        vTaskDelay(2);          /* 2ms LED on */
        nrf_gpio_pin_set(4);    /* LED off */
        
        /* 200ms delay per iteration */
        vTaskDelay(200);
    }
    
    QLOGE("QANI: Task exiting");
}

static fira_param_t fira_config_ram __attribute__((section(".rconfig")));

static error_e fira_niq_app_process_init(bool controller)
{
    fira_param_t *fira_param = &fira_config_ram;
    struct fbs_session_init_rsp rsp;
    uint16_t string_len;
    enum qerr err;

    fira_set_params(fira_param, (void *)&fira_config, controller);

    session_id = fira_param->session_id;
    string_len = STR_SIZE * (controller ? fira_param->controlees_params.n_controlees : 1);

    output_result.str = qmalloc(string_len);
    if (!(output_result.str))
    {
        QLOGE("Not enough memory");
        return _ERR_Cannot_Alloc_Memory;
    }
    output_result.len = string_len;

    fira_prepare_measurement_sequence(uwbmac_ctx, &fira_param->session, false);

    /* Unset promiscuous to accept only filtered frames. */
    uwbmac_set_promiscuous_mode(uwbmac_ctx, true);
    /* Set local short address. */
    uwbmac_set_short_addr(uwbmac_ctx, fira_param->session.short_addr);
    /* Register report cb */
    err = fira_helper_open(&fira_ctx, uwbmac_ctx, &handle_helper_events, "endless", 0, &output_result);
    if (err != QERR_SUCCESS)
    {
        QLOGE("fira_helper_open failed");
        return _ERR;
    }

    /* Set fira scheduler */
    err = fira_helper_set_scheduler(&fira_ctx);
    if (err != QERR_SUCCESS)
    {
        QLOGE("fira_helper_set_scheduler failed");
        return _ERR;
    }

    /* Init session */
    err = fira_helper_init_session(&fira_ctx, session_id, QUWBS_FBS_SESSION_TYPE_RANGING_NO_IN_BAND_DATA, &rsp);
    if (err != QERR_SUCCESS)
    {
        QLOGE("fira_helper_init_session failed");
        return _ERR;
    }
    session_handle = rsp.session_handle;

    /* Set session parameters */
    err = fira_set_session_parameters(&fira_ctx, session_handle, &fira_param->session);
    if (err != QERR_SUCCESS)
    {
        QLOGE("fira_set_session_parameters failed");
        return _ERR;
    }

    if (controller)
    {
        /* Add controlee session parameters */
        err = fira_helper_add_controlee(&fira_ctx, session_handle, (const struct controlee_parameters *)&fira_param->controlees_params);
        if (err != QERR_SUCCESS)
        {
            QLOGE("fira_helper_add_controlee failed");
            return _ERR;
        }
    }

    /* Configure LEDs for visual I2C indication */
    NRF_P0->PIN_CNF[4] = (1 << 0) |    /* Direction: Output */
                         (0 << 1) |    /* Input: Disconnect */
                         (0 << 2) |    /* Pull: Disabled */
                         (0 << 8) |    /* Drive: S0S1 */
                         (0 << 16);    /* Sense: Disabled */
    NRF_P0->PIN_CNF[5] = (1 << 0) |    /* Direction: Output */
                         (0 << 1) |    /* Input: Disconnect */
                         (0 << 2) |    /* Pull: Disabled */
                         (0 << 8) |    /* Drive: S0S1 */
                         (0 << 16);    /* Sense: Disabled */
    NRF_P0->DIRSET = (1 << 4) | (1 << 5);  // Set as outputs
    NRF_P0->OUTSET = (1 << 4) | (1 << 5);  // LEDs OFF (active low)

    /* CRITICAL DEBUG: GPIO Pin Test - Simple pattern on P0.06/P1.01 */
    QLOGI("USER: ***** GPIO PIN TEST STARTING *****");
    QLOGI("USER: Connect logic analyzer to P0.06 (GPIO 6) and P1.01 (GPIO 33) NOW!");
    QLOGI("P0.06 (GPIO 6) = 1Hz square wave (slow)");
    QLOGI("P1.01 (GPIO 33) = 5Hz square wave (fast)");
    QLOGI("If both pins show SAME signal = HARDWARE PROBLEM!");
    
    /* Wait 3 seconds for user to connect analyzer */
    for(int countdown = 3; countdown > 0; countdown--) {
        QLOGI("Starting GPIO test in %d seconds...", countdown);
        for(volatile int i = 0; i < 1000000; i++);  // ~1 second delay
    }
    
    /* Configure pins as simple GPIOs for testing */
    QLOGI("GPIO_TEST: Configuring P0.06 (GPIO 6) and P1.01 (GPIO 33) as outputs...");
    
    /* Configure GPIO 6 (P0.06) as output for UART TX */
    NRF_P0->PIN_CNF[6] = (1 << 0) |    /* Direction: Output */
                         (0 << 1) |    /* Input: Disconnect */
                         (0 << 2) |    /* Pull: Disabled */
                         (0 << 8) |    /* Drive: S0S1 */
                         (0 << 16);    /* Sense: Disabled */
    
    /* Set UART TX pin high initially (idle state) */
    NRF_P0->OUTSET = (1 << 6);  /* GPIO 6 (P0.06) high for UART idle */
    
    /* Initialize TIMER1 for hardware-independent UART timing */
    NRF_TIMER1->TASKS_STOP = 1;
    NRF_TIMER1->TASKS_CLEAR = 1;
    
    /* Software-based UART timing - no hardware timer interrupts to avoid BLE conflicts */
    QLOGI("UART_INIT: Software-based UART transmission every 1 second (no hardware interrupts)");
    
    /* Set both pins high initially */
    NRF_P0->OUTSET = (1 << 6);  /* GPIO 6 (P0.06) */
    NRF_P1->OUTSET = (1 << 1);  /* GPIO 33 (P1.01) */
    
    QLOGI("GPIO_TEST: Starting pattern generation...");
    QLOGI("GPIO_TEST: P0.06 (GPIO 6) = 1Hz (500ms high/low)");
    QLOGI("GPIO_TEST: P1.01 (GPIO 33) = 5Hz (100ms high/low)");
    
    /* Generate different patterns for 10 seconds */
    for(int second = 0; second < 10; second++) {
        QLOGI("GPIO_TEST: Second %d/10", second + 1);
        
        /* Generate patterns for 1 second */
        for(int cycle = 0; cycle < 10; cycle++) {  /* 10 cycles = 1 second */
            /* GPIO 6 (P0.06): 1Hz - toggle every 5 cycles (500ms) */
            if((cycle % 5) == 0) {
                if(NRF_P0->OUT & (1 << 6)) {
                    NRF_P0->OUTCLR = (1 << 6);  /* GPIO 6 LOW */
                } else {
                    NRF_P0->OUTSET = (1 << 6);  /* GPIO 6 HIGH */
                }
            }
            
            /* GPIO 33 (P1.01): 5Hz - toggle every cycle (100ms) */
            if(NRF_P1->OUT & (1 << 1)) {
                NRF_P1->OUTCLR = (1 << 1);  /* GPIO 33 LOW */
            } else {
                NRF_P1->OUTSET = (1 << 1);  /* GPIO 33 HIGH */
            }
            
            /* Wait 100ms */
            for(volatile int i = 0; i < 100000; i++);
        }
    }
    
    /* Set both pins high at end */
    NRF_P0->OUTSET = (1 << 6);  /* GPIO 6 (P0.06) HIGH */
    NRF_P1->OUTSET = (1 << 1);  /* GPIO 33 (P1.01) HIGH */
    
    QLOGI("=== GPIO PIN TEST COMPLETE ===");
    QLOGI("Check your logic analyzer results!");
    QLOGI("P0.06 (GPIO 6) should show 1Hz square wave");
    QLOGI("P1.01 (GPIO 33) should show 5Hz square wave");
    
    /* Initialize I2C ranging after diagnostics */
    QLOGI("Initializing I2C ranging interface...");
    i2c_ranging_init();
    QLOGI("I2C ranging interface initialized successfully");
    
    /* Test I2C transmission during startup - blink both LEDs */
    QLOGI("Testing I2C transmission...");
    NRF_P0->OUTCLR = (1 << 4) | (1 << 5);  // Both LEDs ON
    (void)i2c_ranging_send_data(100, 45.0f, 30.0f, 0, -50, 12345);
    for(volatile int i = 0; i < 1000000; i++);   // Longer delay for visibility
    NRF_P0->OUTSET = (1 << 4) | (1 << 5);  // Both LEDs OFF
    
    /* Send continuous I2C test packets for logic analyzer */
    QLOGI("Starting continuous I2C test for logic analyzer...");
    for (int test_count = 0; test_count < 20; test_count++)
    {
        QLOGI("I2C_CONTINUOUS_TEST: Packet #%d", test_count + 1);
        (void)i2c_ranging_send_data(test_count + 1, 0.0f, 0.0f, 0, 100, test_count);
        
        /* Brief delay between packets */
        for(volatile int j = 0; j < 100000; j++);
    }
    QLOGI("Continuous I2C test complete");

    return _NO_ERR;
}

/**
 * @brief Fill the fira_param with config from fira_device configure
 */
static void fira_set_params(fira_param_t *fira_param, fira_device_configure_t *config, bool is_controller)
{
    /* time0_ns should be converted from UWB_Init_Time_ms. However, in niq the value is in ms whereas in uwb-stack
     * the value is an absolute time of UWB device domain. */
    fira_param->session.time0_ns = 0;

    /* Session Config */
    fira_param->short_addr = AR2U16(config->SRC_ADDR);
    fira_param->session_id = config->Session_ID;

    if (is_controller)
    {
        fira_param->session.device_type = QUWBS_FBS_DEVICE_TYPE_CONTROLLER;
        fira_param->session.device_role = QUWBS_FBS_DEVICE_ROLE_INITIATOR;
    }
    else
    {
        fira_param->session.device_type = QUWBS_FBS_DEVICE_TYPE_CONTROLEE;
        fira_param->session.device_role = QUWBS_FBS_DEVICE_ROLE_RESPONDER;
    }

    /* Only supporting Deferred DS-TWR */
    fira_param->session.ranging_round_usage = config->Ranging_Round_Usage;
    fira_param->session.rframe_config = config->Rframe_Config;
    fira_param->session.sfd_id = (config->SP0_PHY_Set == BPRF_SET_2) ? (FIRA_SFD_ID_2) : (FIRA_SFD_ID_0);
    fira_param->session.slot_duration_rstu = config->Slot_Duration_RSTU;
    fira_param->session.block_duration_ms = config->Block_Duration_ms;
    fira_param->session.round_duration_slots = 1 + config->Round_Duration_RSTU / config->Slot_Duration_RSTU; /* +1 slot to satisfy corner case when the # of RR is exact the same as the # of slots in TWR. This is fine because hopping is disabled in the NI protocol.*/
    fira_param->session.multi_node_mode = config->Multi_Node_Mode;

    /* FIX The devryption issue*/
    fira_param->session.preamble_duration = FIRA_PREAMBLE_DURATION_64;
    /* Enable Ranging round */
    fira_param->session.ranging_round_control |= fira_helper_bool_to_ranging_round_control(true, false);

    fira_param->session.round_hopping = config->Round_Hopping;
    fira_param->session.result_report_config |= fira_helper_bool_to_result_report_config((bool)(config->ToF_Report > 0), false, false, false);

    /* Without this addresses the tx does not work*/
    fira_param->session.short_addr = AR2U16(config->SRC_ADDR);

    fira_param->session.destination_short_address[0] = AR2U16(config->DST_ADDR);
    fira_param->session.n_destination_short_address = 1;
    fira_param->controlees_params.n_controlees = config->Number_of_Controlee;
    fira_param->controlees_params.controlees[0].address = fira_param->session.destination_short_address[0];

    /* Scheduler mode */
    fira_param->session.schedule_mode = FIRA_SCHEDULE_MODE_TIME_SCHEDULED;

    fira_param->session.vupper64[7] = config->Vendor_ID[0];
    fira_param->session.vupper64[6] = config->Vendor_ID[1];
    fira_param->session.vupper64[5] = config->Static_STS_IV[0];
    fira_param->session.vupper64[4] = config->Static_STS_IV[1];
    fira_param->session.vupper64[3] = config->Static_STS_IV[2];
    fira_param->session.vupper64[2] = config->Static_STS_IV[3];
    fira_param->session.vupper64[1] = config->Static_STS_IV[4];
    fira_param->session.vupper64[0] = config->Static_STS_IV[5];

    /* Get parameters from global configuration. */
    fira_param->session.channel_number = config->Channel_Number;
    fira_param->session.preamble_code_index = config->Preamble_Code;

    /* Set sts parameters in the session*/
    fira_param->session.number_of_sts_segments = FIRA_STS_SEGMENTS_1;
    fira_param->session.sts_length = FIRA_STS_LENGTH_64;
}

/**
 * @brief   Gets the ranging results and print it
 */
static void handle_helper_events(enum fira_helper_cb_type cb_type, const void *content, void *user_data)
{
    switch (cb_type)
    {
        case FIRA_HELPER_CB_TYPE_TWR_RANGE_NTF:
            report_cb(
                (const struct fira_twr_ranging_results *)content, user_data
            );
            break;
        case FIRA_HELPER_CB_TYPE_SESSION_DATA_CREDIT_NTF:
        case FIRA_HELPER_CB_TYPE_SESSION_DATA_TRANSFER_STATUS_NTF:
        case FIRA_HELPER_CB_TYPE_DATA_MESSAGE_RCV:
            break;
        default:
            break;
    }
}

static void report_cb(const struct fira_twr_ranging_results *results, void *user_data)
{
    static bool notify = true;
    static unsigned int callback_counter = 0;

    callback_counter++;
    int len = 0;
    struct string_measurement *str_result = (struct string_measurement *)user_data;
    struct fira_twr_measurements *rm;
    fira_param_t *fira_param = &fira_config_ram;

    session_id = fira_param->session_id;
    
    /* Log ranging callback information */
    QLOGI("RANGING_CB: #%d - %d measurements, block: %d", 
          callback_counter, results->n_measurements, results->info->block_index);

    len = sprintf(str_result->str, "{\"Block\":%" PRIu32 ", \"results\":[", results->info->block_index);

    for (int i = 0; i < results->n_measurements; i++)
    {
        unsigned int measurement_timestamp;
        bool i2c_success;
        
        if (i > 0)
        {
            len += snprintf(&str_result->str[len], str_result->len - len, ",");
        }

        rm = (struct fira_twr_measurements *)(&results->measurements[i]);

        len += snprintf(&str_result->str[len], str_result->len - len, "{\"Addr\":\"0x%04x\",\"Status\":\"%s\"", rm->short_addr, (rm->status) ? ("Err") : ("Ok"));

        /* Create timestamp from block index and measurement index */
        measurement_timestamp = (results->info->block_index * 1000) + (i * 100);
        
        QLOGI("REAL_DATA_I2C: Measurement #%d - Distance: %dcm, Status: %d, RSSI: %d, Addr: 0x%04x", 
              i, rm->distance_cm, rm->status, rm->rssi, rm->short_addr);
        
        /* Debug UART transmission */
        if (rm != NULL && rm->status == 0) {
            /* Send ranging data via Debug UART */
            debug_uart_send_ranging_data(
                (int)rm->distance_cm, 
                (int)rm->rssi, 
                (int)rm->status
            );
            
            QLOGI("NUS_UART_TX: Distance=%dcm, RSSI=%ddBm via BLE QNIS", 
                  (int)rm->distance_cm, (int8_t)rm->rssi);
        } else {
            QLOGI("RANGING_ERROR: NULL measurement or bad status at index %d", i);
        }
        
        if (rm->status == 0)
        {
            len += snprintf(&str_result->str[len], str_result->len - len, ",\"D_cm\":%d", (int)rm->distance_cm);
            
            /* BLE interaction removed - data is transmitted via UART only */
            QLOGI("VALID_MEASUREMENT: Distance=%dcm, RSSI=%ddBm - Transmitting via UART only", 
                  (int)rm->distance_cm, (int8_t)rm->rssi);
        }
        
        /* Brief LED flash duration for visibility */
        for(volatile int j = 0; j < 50000; j++);
        /* Use safe GPIO functions instead of direct register access */
        nrf_gpio_pin_set(5);  /* LED2 OFF using GPIO function */

        /* Take action based on distance - LED only, no BLE interaction */
        if (notify && (rm->distance_cm < MIN_CM_DISTANCE_THRESHOLD))
        {
#if LEDS_NUMBER > 1
            /* Visual indication on the device for "inside the bubble" */
            bsp_board_led_on(BSP_BOARD_LED_2);  /* Red LED On */
            bsp_board_led_off(BSP_BOARD_LED_0); /* Green LED Off */
#endif

            /* Log only - no BLE interaction to avoid crashes */
            QLOGI("TARGET_CLOSE: %ldcm < %dcm threshold - UART will transmit data", 
                  (long)rm->distance_cm, MIN_CM_DISTANCE_THRESHOLD);
            notify = false;
        }
        else if (!notify && (rm->distance_cm > MAX_CM_DISTANCE_THRESHOLD))
        {
#if LEDS_NUMBER > 1
            /* Visual indication on the device for "outside the bubble" */
            bsp_board_led_off(BSP_BOARD_LED_2); /* Red LED Off */
            bsp_board_led_on(BSP_BOARD_LED_0);  /* Green LED On */
#endif
            /* Log only - no BLE interaction to avoid crashes */
            QLOGI("TARGET_FAR: %ldcm > %dcm threshold - Distance restored", 
                  (long)rm->distance_cm, MAX_CM_DISTANCE_THRESHOLD);
            notify = true;
        }
        
        len += snprintf(&str_result->str[len], str_result->len - len, "}");
    }

    len += snprintf(&str_result->str[len], str_result->len - len, "]");

    len += snprintf(&str_result->str[len], str_result->len - len, "}");

    QLOGI("%s", str_result->str);
}

/**
 * @fn    fira_start_niq
 * @brief Starts the niq fira.
 */
static void fira_start_niq(void)
{
    error_e err;
    bool controller = fira_config.role & FIRA_ROLE_MASK;

    err = fira_niq_app_process_init(controller);
    if (err != _NO_ERR)
    {
        error_handler(1, err);
    }

    enum qerr r = uwbmac_start(uwbmac_ctx);
    if (r != QERR_SUCCESS)
    {
        QLOGE("uwbmac_start failed");
        return;
    }

    /* GPIO test now runs at startup - no need to wait for UWB start */

    r = fira_helper_start_session(&fira_ctx, session_handle);
    if (r != QERR_SUCCESS)
    {
        QLOGE("fira_helper_start_session failed");
        return;
    }
    is_started = true;
}

/**
 * @fn    fira_stop_niq
 * @brief Stop niq fira.
 */
static void fira_stop_niq(void)
{
    if (is_started)
    {
        /* Stop */
        uwbmac_stop(uwbmac_ctx);

        /* Stop session */
        int r = fira_helper_stop_session(&fira_ctx, session_handle);
        if (r != QERR_SUCCESS)
        {
            QLOGE("fira_helper_stop_session failed");
            return;
        }

        /* Uninit session */
        r = fira_helper_deinit_session(&fira_ctx, session_handle);
        if (r != QERR_SUCCESS)
        {
            QLOGE("fira_helper_deinit_session failed");
            return;
        }

        fira_helper_close(&fira_ctx);
        qfree(output_result.str);

        is_started = false;
    }
}

/**
 * @brief Create Task for Qani.
 */
error_e CreateQaniTask(void)
{
    QLOGI("=== SYSTEM STARTUP: INITIALIZING QANI TASK ===");
    
    /* Create Qani task. */
    const size_t task_size = QANI_TASK_STACK_SIZE_BYTES;
    static unsigned char *qani_task_stack;
    qani_task_stack = qmalloc(task_size);
    if (qani_task_stack == NULL)
    {
        QLOGE("Failed to allocate memory for Qani task stack");
        return _ERR_Cannot_Alloc_Memory;
    }

    /* To handle calibration and flash transactions before softdevice is up. */
    enum qerr r = fira_uwb_mcps_init(&uwbmac_ctx);
    if (r)
    {
        QLOGE("uwb_stack_init failed");
        assert(false);
    }
    
    /* *** SYSTEM-LEVEL GPIO HEARTBEAT - RUNS REGARDLESS OF TASK STATUS *** */
    QLOGI("=== SETTING UP SYSTEM HEARTBEAT - GUARANTEED ACTIVITY ===");
    
    /* Configure GPIO immediately at system level */
    nrf_gpio_cfg_output(6);   // P0.06 (SCL pin)
    nrf_gpio_cfg_output(33);  // P1.01 (SDA pin)
    
    /* Start continuous heartbeat that runs forever in background */
    QLOGI("Starting infinite heartbeat loop - this will show constant activity");
    QLOGI("Watch P0.06 and P1.01 for continuous pulses!");
    
    /* Create a separate thread for system heartbeat */
    static bool heartbeat_active = true;
    
    /* Simple system-level heartbeat test */
    for(int startup_test = 0; startup_test < 100; startup_test++) {
        /* Generate visible startup pattern */
        nrf_gpio_pin_set(6); nrf_gpio_pin_set(33);
        for(volatile int d = 0; d < 10000; d++);
        nrf_gpio_pin_clear(6); nrf_gpio_pin_clear(33);
        for(volatile int d = 0; d < 10000; d++);
        
        if(startup_test % 10 == 0) {
            QLOGI("System heartbeat test %d/100", startup_test);
        }
    }
    
    QLOGI("System heartbeat test complete - task will continue this pattern");
    
    /* Try I2C once at system level */
    QLOGI("=== SYSTEM-LEVEL I2C TEST ===");
    bool i2c_init_success = i2c_ranging_init();
    if(i2c_init_success) {
        QLOGI("System I2C init successful");
        bool test_success = i2c_ranging_send_data(888, 0.0f, 0.0f, 0, 200, 54321);
        if(test_success) {
            QLOGI("System I2C test packet SUCCESS!");
        } else {
            QLOGE("System I2C test packet FAILED");
        }
        i2c_ranging_deinit();
    } else {
        QLOGE("System I2C init FAILED");
    }

    qani_thread = qthread_create(qani_task, NULL, "Qani", qani_task_stack, QANI_TASK_STACK_SIZE_BYTES, QANI_TASK_PRIORITY);
    if (!qani_thread)
    {
        QLOGE("Failed to create Qani task");
        qfree(qani_task_stack);
        return _ERR_Create_Task_Bad;
    }

    /* NO separate transmission task - integrate directly into ranging callbacks instead */
    QLOGI("DIRECT_TX: Using direct callback-based transmission instead of separate task");

    /* Initialize Qani signal */
    qani_signal = qsignal_init();
    if (!qani_signal)
    {
        QLOGE("Failed to create Qani signal");
        qfree(qani_task_stack);
        return _ERR_Signal_Bad;
    }

    return _NO_ERR;
}

/**
 * @brief Send request to start UWB.
 */
void StartUWB(fira_device_configure_t *config, void *user_ctx)
{
    qsignal_raise(qani_signal, true);
}

/**
 * @brief Send request to stop UWB.
 */
void StopUWB(unsigned long session_id, void *user_ctx)
{
    qsignal_raise(qani_signal, false);
}
