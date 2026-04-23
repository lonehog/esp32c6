#ifndef AIR_QUALITY_ML_H
#define AIR_QUALITY_ML_H

#include <stdint.h>

// returns 0=clean 1=moderate 2=poor
int classify_air_quality(float temp, float hum, uint32_t tvoc, uint32_t eco2, uint8_t aqi);

#endif