cmake_minimum_required(VERSION 3.23)

idf_component_register(
    SRCS "test_sensors.c" "../main/sensors.c"
    INCLUDE_DIRS "." "../main"
    REQUIRES driver esp_ens160 esp_ahtxx unity
)