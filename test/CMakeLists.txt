cmake_minimum_required(VERSION 3.23)

idf_component_register(
    SRCS "test_sensors.c"
    INCLUDE_DIRS "."
    REQUIRES main unity
)