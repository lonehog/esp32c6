# This registers the "main" folder as a component

cmake_minimum_required(VERSION 3.23)
idf_component_register(
    SRCS "main.c" "sensors.c"
    INCLUDE_DIRS "."
    REQUIRES driver esp_ens160 esp_ahtxx
)