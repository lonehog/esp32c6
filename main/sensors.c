#include "sensors.h"
#include "esp_log.h"

static const char *TAG = "SENSORS";


//fucntion for i2c master bus configuration based on driver/i2c_master.h
esp_err_t init_i2c_bus(i2c_master_bus_handle_t *out_bus){
    i2c_master_bus_config_t cfg = {
        .i2c_port           = I2C_PORT,
        .sda_io_num         = I2C_SDA_GPIO,
        .scl_io_num         = I2C_SCL_GPIO,
        .clk_source         = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt  = 7,
    //  .intr_priority      = ,
    //  .trans_queue_Depth  = ,

    };
    return i2c_new_master_bus(&cfg,out_bus);
}

//function to initialise ens160 and aht21 sensors
esp_err_t init_i2c_sensors(i2c_master_bus_handle_t bus, ahtxx_handle_t *out_aht, ens160_handle_t *out_ens) {
    // used aht10 since ahtxx driver does crc and my sensor does not support CRC
    ahtxx_config_t aht_cfg = {
    .i2c_address     = I2C_AHTXX_DEV_ADDR,
    .i2c_clock_speed = I2C_AHTXX_DEV_CLK_SPD,
    .sensor_type     = AHTXX_AHT10    
    };
    esp_err_t ret = ahtxx_init(bus,&aht_cfg, out_aht);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "AHT initialisation failed: %s", esp_err_to_name(ret));
        return ret;
    }

    // used macro for config since ens160 does not need any chnages
    ens160_config_t ens_cfg = I2C_ENS160_CONFIG_DEFAULT;
    ret = ens160_init(bus, &ens_cfg, out_ens);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "ENS160 initialisation failed: %s", esp_err_to_name(ret));
        return ret;
    }

    // set the ens160 to standard mode i.e 0x02 using macro
    ret = ens160_enable_standard_mode(*out_ens);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "ENS160 caanot be set: %s", esp_err_to_name(ret));
        return ret;
    }

    return ESP_OK;
}

//fucntion that simplifies collecting AHT data and feeding into ENS for better accuracy
esp_err_t read_room_data(ahtxx_handle_t aht, ens160_handle_t ens, 
                        ens160_air_quality_data_t *aqd, float *temp, float *hum) {
    esp_err_t ret = ahtxx_get_measurement(aht, temp, hum);
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "AHT reading failed: %s", esp_err_to_name(ret));
        return ret;
    }
    ret = ens160_set_compensation_factors(ens, *temp, *hum);
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "ENS160 setting comp failed: %s", esp_err_to_name(ret));
        return ret;
    }
    ret = ens160_get_measurement(ens, aqd);
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "ENS160 reading failed: %s", esp_err_to_name(ret));
        return ret;
    }
    return ESP_OK;
}   
                        




    


   
