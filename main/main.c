#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_err.h"

// our i2c bus headers
#include "driver/i2c_master.h"
#include "ens160.h"
#include "ahtxx.h"

// define our i2c pins for esn+aht combo sensor
#define I2C_SDA_GPIO        18
#define I2C_SCL_GPIO        19
#define I2C_FREQ_HZ         100000     
#define I2C_PORT            I2C_NUM_0

//ENS160 has address when  ADDR pin LOW 0x52, High 0x53
//for AHT21  it is fixed at 0x38
// find and use macros if you can 

static const char *TAG1 = "CHECKUP";
static const char *TAG2 = "WORKING";



void app_main(void){

    esp_err_t ret;

    //i2c master bus configuration from driver/i2c_master.h
    i2c_master_bus_config_t master_bus_cfg = {
        .i2c_port           = I2C_PORT,
        .sda_io_num         = I2C_SDA_GPIO,
        .scl_io_num         = I2C_SCL_GPIO,
        .clk_source         = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt  = 7 ,
    //  .intr_priority      = ,
    //  .trans_queue_Depth  = ,

    };
    i2c_master_bus_handle_t master_bus;
    ESP_ERROR_CHECK(i2c_new_master_bus(&master_bus_cfg,&master_bus));
    ESP_LOGI(TAG1, "I2C BUS is Ready");

    //-----------------------------------------------
    //I2C Bus SCAN
    ESP_LOGI("SCAN", "Scanning I2C bus...");
    for (uint8_t addr = 1; addr < 127; addr++) {
        esp_err_t ret = i2c_master_probe(master_bus, addr, 50);
        if (ret == ESP_OK) {
            ESP_LOGI("SCAN", "Found device at 0x%02X", addr);
        }
    }
    ESP_LOGI("SCAN", "Scan complete");


    //-----------------------------------------------


    // macro since it has predefined clockspeed same and pinaddr 0x38 and 0x53
    ahtxx_config_t aht_cfg = {
    .i2c_address     = I2C_AHTXX_DEV_ADDR,
    .i2c_clock_speed = I2C_AHTXX_DEV_CLK_SPD,
    .sensor_type     = AHTXX_AHT10    // ← forces 6-byte read, no CRC
};
    ahtxx_handle_t aht;
    // error checl
    ahtxx_init(master_bus,&aht_cfg, &aht);
    ESP_LOGI(TAG1,"AHT is Ready");

    //error check and monitor initialisation
    ens160_config_t ens_cfg= I2C_ENS160_CONFIG_DEFAULT;
    ens160_handle_t ens;

    //error check and monitor initialisation
    ens160_init(master_bus, &ens_cfg, &ens);
    ESP_LOGI(TAG1,"ENS is Ready");
    ens160_enable_standard_mode(ens);


    // set some initial values
    float    temperature    = 25.0f;
    float    humidity       = 30.0f;

    ens160_air_quality_data_t ens_data = {
            .uba_aqi        = 0,    
            .tvoc           = 0,       
            .etoh           = 0,       
            .eco2           = 0,       
    };


    while (1){

        ret = ahtxx_get_measurement(aht, &temperature, &humidity);
        if (ret != ESP_OK){
            ESP_LOGW(TAG2,"AHT is reading wrong");
        }

        ens160_set_compensation_factors(ens, temperature ,humidity);
        ens160_get_measurement(ens, &ens_data);

        // tiny Ui like maybe btop like
        ESP_LOGI(TAG2, "╔══════════════════════════╗");
        ESP_LOGI(TAG2, "  Temp     : %6.2f °C",      temperature);
        ESP_LOGI(TAG2, "  Humidity : %6.2f %%RH",    humidity);
        ESP_LOGI(TAG2, "  AQI      : %u  ",    ens_data.uba_aqi);
        ESP_LOGI(TAG2, "  TVOC     : %u ppb",        ens_data.tvoc);
        ESP_LOGI(TAG2, "  eCO2     : %u ppm",        ens_data.eco2);
        ESP_LOGI(TAG2, "╚══════════════════════════╝");

        vTaskDelay(pdMS_TO_TICKS(2000));





    }
    





}

