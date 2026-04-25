#ifndef INFLUX_H
#define INFLUX_H

#include <stdint.h>
#include "esp_err.h"

esp_err_t influx_init(void);
esp_err_t influx_push(float temp, float hum, uint32_t tvoc, uint32_t eco2, uint8_t ens_aqi, uint8_t ml_class);

#endif