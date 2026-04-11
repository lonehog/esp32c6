cmake_minimum_required(VERSION 3.23)

#added test dir 
set(EXTRA_COMPONENT_DIRS "test")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)

project(esp32c6_nn)