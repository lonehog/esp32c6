#ifndef WIFI_H
#define WIFI_H

#include "esp_err.h"

// blocks until WiFi connected and NTP time synced
esp_err_t wifi_init(void);

#endif