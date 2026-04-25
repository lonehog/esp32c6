cmake_minimum_required(VERSION 3.23)

if(BUILD_TEST)
  idf_component_register(
      SRCS "sensors.c"
      INCLUDE_DIRS "."
      REQUIRES driver esp_ens160 esp_ahtxx
  )
else()
  idf_component_register(
      SRCS "main.c" "sensors.c" "air_quality_ml.c" "wifi.c" "influx.c"
      INCLUDE_DIRS "."
      REQUIRES driver esp_ens160 esp_ahtxx esp_wifi esp_netif esp_http_client nvs_flash
  )
endif()