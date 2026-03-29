#ifndef SENSORS_H
#define SENSORS_H

// drivers for i2c , ens160 and aht21
#include "driver/i2c_master.h"
#include "ens160.h"
#include "ahtxx.h"

// pins for i2c bus and 
#define I2C_SDA_GPIO        18
#define I2C_SCL_GPIO        19
#define I2C_PORT            I2C_NUM_0

//super simple
esp_err_t init_i2c_bus(i2c_master_bus_handle_t *out_bus);
esp_err_t init_i2c_sensors(i2c_master_bus_handle_t bus, ahtxx_handle_t *out_aht, ens160_handle_t *out_ens);
esp_err_t read_room_data(ahtxx_handle_t aht, ens160_handle_t ens, ens160_air_quality_data_t *aqd, float *temp, float *hum);

#endif
