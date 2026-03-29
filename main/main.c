#include "sensors.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"


static const char *TAG = "MAIN";


void app_main(void) {
    i2c_master_bus_handle_t bus;
    ahtxx_handle_t aht;
    ens160_handle_t ens;

    ESP_ERROR_CHECK(init_i2c_bus(&bus));
    ESP_LOGI(TAG, "I2C bus ready");
    ESP_ERROR_CHECK(init_i2c_sensors(bus, &aht, &ens));
    ESP_LOGI(TAG, "Sensors ready");

    float temperature, humidity;
    ens160_air_quality_data_t aqd;
    while (1) {
        if (read_room_data(aht, ens, &aqd, &temperature, &humidity) == ESP_OK) {
             // tiny Ui like maybe btop like
            ESP_LOGI(TAG, "╔══════════════════════════╗");
            ESP_LOGI(TAG, "  Temp     : %6.2f °C",      temperature);
            ESP_LOGI(TAG, "  Humidity : %6.2f %%RH",    humidity);
            ESP_LOGI(TAG, "  AQI      :  %u  ",         aqd.uba_aqi);
            ESP_LOGI(TAG, "  TVOC     :  %u ppb",       aqd.tvoc);
            ESP_LOGI(TAG, "  eCO2     :  %u ppm",       aqd.eco2);
            ESP_LOGI(TAG, "╚══════════════════════════╝");
        } 
        else {
            ESP_LOGW(TAG, "Sensor read failed");
        }
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}

