#ifndef REMOTE_WIRELESS_H
#define REMOTE_WIRELESS_H

#include <stdbool.h>

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

esp_err_t remote_wireless_init(void);
bool remote_wireless_is_connected(void);

#ifdef __cplusplus
}
#endif

#endif
