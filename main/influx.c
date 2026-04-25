#include "influx.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include <string.h>
#include <stdio.h>
#include <time.h>
#include <sys/time.h>

static const char *TAG = "INFLUX";

esp_err_t influx_init(void) {
    char url[256];
    snprintf(url, sizeof(url), "%s/health", CONFIG_INFLUX_URL);

    esp_http_client_config_t cfg = {
        .url = url,
        .method = HTTP_METHOD_GET,
        .timeout_ms = 5000,
    };

    esp_http_client_handle_t client = esp_http_client_init(&cfg);
    if (!client) {
        ESP_LOGE(TAG, "http client init failed");
        return ESP_FAIL;
    }

    esp_http_client_set_header(client, "Authorization", "Token " CONFIG_INFLUX_TOKEN);
    esp_err_t err = esp_http_client_perform(client);

    if (err == ESP_OK) {
        int status = esp_http_client_get_status_code(client);
        if (status == 200) {
            ESP_LOGI(TAG, "influxdb ok");
        } else {
            ESP_LOGW(TAG, "influxdb returned %d", status);
        }
    } else {
        ESP_LOGW(TAG, "influxdb unreachable: %s", esp_err_to_name(err));
    }

    esp_http_client_cleanup(client);
    return err;
}

esp_err_t influx_push(float temp, float hum, uint32_t tvoc, uint32_t eco2, uint8_t ens_aqi, uint8_t ml_class) {
    struct timeval tv_now;
    gettimeofday(&tv_now, NULL);
    int64_t ts_ms = ((int64_t)tv_now.tv_sec * 1000LL) + ((int64_t)tv_now.tv_usec / 1000LL);

    char line[256];
    int len = snprintf(line, sizeof(line),
        "room_sensors ens_aqi=%u,ml_class=%u,temp=%.2f,hum=%.2f,tvoc=%lu,eco2=%lu %lld",
        ens_aqi, ml_class, temp, hum,
        (unsigned long)tvoc, (unsigned long)eco2,
        (long long)ts_ms);

    if (len < 0 || len >= sizeof(line)) {
        ESP_LOGE(TAG, "line too long");
        return ESP_FAIL;
    }

    char url[256];
    snprintf(url, sizeof(url), "%s/api/v2/write?org=%s&bucket=%s&precision=ms",
             CONFIG_INFLUX_URL, CONFIG_INFLUX_ORG, CONFIG_INFLUX_BUCKET);

    esp_http_client_config_t http_cfg = {
        .url = url,
        .method = HTTP_METHOD_POST,
        .timeout_ms = 5000,
    };

    esp_http_client_handle_t client = esp_http_client_init(&http_cfg);
    if (!client) {
        ESP_LOGE(TAG, "http client init failed");
        return ESP_FAIL;
    }

    esp_http_client_set_header(client, "Authorization", "Token " CONFIG_INFLUX_TOKEN);
    esp_http_client_set_header(client, "Content-Type", "text/plain; charset=utf-8");
    esp_http_client_set_post_field(client, line, len);

    esp_err_t err = esp_http_client_perform(client);

    if (err == ESP_OK) {
        int status = esp_http_client_get_status_code(client);
        if (status == 204) {
            ESP_LOGI(TAG, "pushed ok");
        } else {
            ESP_LOGW(TAG, "influx returned %d", status);
        }
    } else {
        ESP_LOGW(TAG, "http failed: %s", esp_err_to_name(err));
    }

    esp_http_client_cleanup(client);
    return err;
}