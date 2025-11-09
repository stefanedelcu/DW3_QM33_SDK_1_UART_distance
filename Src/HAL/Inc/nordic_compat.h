#ifndef NORDIC_COMPAT_H
#define NORDIC_COMPAT_H

#include <stdint.h>

// Define ret_code_t if not already defined
#ifndef ret_code_t
typedef uint32_t ret_code_t;
#endif

// Define APP_ERROR_CHECK as a no-op if not defined
#ifndef APP_ERROR_CHECK
#define APP_ERROR_CHECK(err_code) do { } while(0)
#endif

// Define NRF_SUCCESS if not already defined by SoftDevice
#ifndef NRF_SUCCESS
#define NRF_SUCCESS 0
#endif

#endif // NORDIC_COMPAT_H