#include "air_quality_ml.h"
#include <string.h>

// code copied from synthetic_model.c
static void add_vectors(double *v1, double *v2, int size, double *result) {
    for (int i = 0; i < size; ++i)
        result[i] = v1[i] + v2[i];
}

static void mul_vector_number(double *v1, double num, int size, double *result) {
    for (int i = 0; i < size; ++i)
        result[i] = v1[i] * num;
}

static void score(double *input, double *output) {
    double var0[3];
    double var1[3];
    double var2[3];
    double var3[3];
    double var4[3];
    double var5[3];
    if (input[2] <= 135.5) {
        memcpy(var5, (double[]){1.0, 0.0, 0.0}, 3 * sizeof(double));
    } else {
        if (input[3] <= 1000.0) {
            memcpy(var5, (double[]){0.0, 1.0, 0.0}, 3 * sizeof(double));
        } else {
            memcpy(var5, (double[]){0.0, 0.0, 1.0}, 3 * sizeof(double));
        }
    }

    double var6[3];
    if (input[3] <= 592.0) {
        memcpy(var6, (double[]){1.0, 0.0, 0.0}, 3 * sizeof(double));
    } else {
        if (input[4] <= 3.5) {
            memcpy(var6, (double[]){0.0, 1.0, 0.0}, 3 * sizeof(double));
        } else {
            memcpy(var6, (double[]){0.0, 0.0, 1.0}, 3 * sizeof(double));
        }
    }
    add_vectors(var5, var6, 3, var4);

    double var7[3];
    if (input[1] <= 44.02499961853027) {
        if (input[0] <= 27.734999656677246) {
            if (input[2] <= 139.5) {
                memcpy(var7, (double[]){1.0, 0.0, 0.0}, 3 * sizeof(double));
            } else {
                memcpy(var7, (double[]){0.0, 1.0, 0.0}, 3 * sizeof(double));
            }
        } else {
            if (input[0] <= 34.510000228881836) {
                memcpy(var7, (double[]){0.0, 1.0, 0.0}, 3 * sizeof(double));
            } else {
                memcpy(var7, (double[]){0.0, 0.0, 1.0}, 3 * sizeof(double));
            }
        }
    } else {
        if (input[3] <= 1000.0) {
            if (input[3] <= 580.0) {
                memcpy(var7, (double[]){1.0, 0.0, 0.0}, 3 * sizeof(double));
            } else {
                memcpy(var7, (double[]){0.0, 1.0, 0.0}, 3 * sizeof(double));
            }
        } else {
            memcpy(var7, (double[]){0.0, 0.0, 1.0}, 3 * sizeof(double));
        }
    }
    add_vectors(var4, var7, 3, var3);

    double var8[3];
    if (input[4] <= 3.5) {
        if (input[2] <= 135.5) {
            memcpy(var8, (double[]){1.0, 0.0, 0.0}, 3 * sizeof(double));
        } else {
            memcpy(var8, (double[]){0.0, 1.0, 0.0}, 3 * sizeof(double));
        }
    } else {
        memcpy(var8, (double[]){0.0, 0.0, 1.0}, 3 * sizeof(double));
    }
    add_vectors(var3, var8, 3, var2);

    double var9[3];
    if (input[2] <= 499.5) {
        if (input[2] <= 135.5) {
            memcpy(var9, (double[]){1.0, 0.0, 0.0}, 3 * sizeof(double));
        } else {
            memcpy(var9, (double[]){0.0, 1.0, 0.0}, 3 * sizeof(double));
        }
    } else {
        memcpy(var9, (double[]){0.0, 0.0, 1.0}, 3 * sizeof(double));
    }
    add_vectors(var2, var9, 3, var1);

    mul_vector_number(var1, 0.2, 3, var0);
    memcpy(output, var0, 3 * sizeof(double));
}

int classify_air_quality(float temp, float hum, uint32_t tvoc, uint32_t eco2, uint8_t aqi) {
    double input[5] = {(double)temp, (double)hum, (double)tvoc, (double)eco2, (double)aqi};
    double output[3];
    score(input, output);

    int best = 0;
    double max_val = output[0];
    for (int i = 1; i < 3; i++) {
        if (output[i] > max_val) {
            max_val = output[i];
            best = i;
        }
    }
    return best;
}