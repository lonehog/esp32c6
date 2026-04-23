cmake_minimum_required(VERSION 3.23)

if(BUILD_TEST)
  idf_component_register(
      SRCS "sensors.c"
      INCLUDE_DIRS "."
      REQUIRES driver esp_ens160 esp_ahtxx
  )
else()
  idf_component_register(
      SRCS "main.c" "sensors.c" "air_quality_ml.c"
      INCLUDE_DIRS "."
      REQUIRES driver esp_ens160 esp_ahtxx
  )
endif()