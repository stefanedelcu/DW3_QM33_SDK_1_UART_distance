#ifndef GPIO_TEST_H
#define GPIO_TEST_H

#include <stdint.h>

/**
 * @brief Initialize GPIO pins for testing
 */
void gpio_test_init(void);

/**
 * @brief Toggle GPIO pins to verify they're working
 */
void gpio_test_toggle_pins(void);

#endif // GPIO_TEST_H