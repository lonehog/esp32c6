#include "sensors.h"
#include "wifi.h"
#include "influx.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "air_quality_ml.h"

static const char *TAG = "MAIN";

void app_main(void) {
    ESP_ERROR_CHECK(wifi_init());

    i2c_master_bus_handle_t bus;
    ahtxx_handle_t aht;
    ens160_handle_t ens;

    ESP_ERROR_CHECK(init_i2c_bus(&bus));
    ESP_LOGI(TAG, "I2C bus ready");
    ESP_ERROR_CHECK(init_i2c_sensors(bus, &aht, &ens));
    ESP_LOGI(TAG, "Sensors ready");

    influx_init();

    float temperature, humidity;
    ens160_air_quality_data_t aqd;
    while (1) {
        if (read_room_data(aht, ens, &aqd, &temperature, &humidity) == ESP_OK) {
           int quality = classify_air_quality(temperature, humidity, aqd.tvoc, aqd.eco2, aqd.uba_aqi);
           const char* labels[] = {"CLEAN", "MODERATE", "POOR"};

             // tiny Ui like maybe btop like
           ESP_LOGI(TAG, "╔══════════════════════════╗");
           ESP_LOGI(TAG, "  Temp     : %6.2f °C",      temperature);
           ESP_LOGI(TAG, "  Humidity : %6.2f %%RH",    humidity);
           ESP_LOGI(TAG, "  AQI      :  %u  ",          aqd.uba_aqi);
           ESP_LOGI(TAG, "  TVOC     :  %u ppb",       aqd.tvoc);
           ESP_LOGI(TAG, "  eCO2     :  %u ppm",       aqd.eco2);
           ESP_LOGI(TAG, "  AI Stat  : [%s]",          labels[quality]);
           ESP_LOGI(TAG, "╚══════════════════════════╝");

           influx_push(temperature, humidity, aqd.tvoc, aqd.eco2, aqd.uba_aqi, quality);

           /*
            capture dataset via UART for training ml model
            capture on laptop  for collection
            printf("%0.2f,%0.2f,%u,%u,%u\n",temperature, humidity,
                    aqd.tvoc, aqd.eco2, aqd.uba_aqi);
            */
        }
        else {
            ESP_LOGW(TAG, "Sensor read failed");
        }
        vTaskDelay(pdMS_TO_TICKS(CONFIG_INFLUX_INTERVAL_MS));
    }
}