cmake_minimum_required(VERSION 3.23)

if(BUILD_TEST)
  set(EXTRA_COMPONENT_DIRS "test")
endif()

include($ENV{IDF_PATH}/tools/cmake/project.cmake)

project(esp32c6_nn)