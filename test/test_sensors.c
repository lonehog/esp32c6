#include <unity.h>
#include <math.h>
#include "sensors.h"
#include "driver/i2c_master.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static i2c_master_bus_handle_t bus;
static ahtxx_handle_t aht;
static ens160_handle_t ens;

static const char *TAG = "TEST";

// unity wants these, not using setup/teardown since we got real hardware connected to esp32
// re initing before every test is wasteful and slow
void setUp(void) {}
void tearDown(void) {}

// cosplaying as real tester for future me 
// all of these tests are not realisti and not really needed
// some tests are purely for sake of pushing  sensors, communications and accuracy to limits/fun

// 1.Unit testing 

// does the i2c bus even initialise
void test_init_i2c_bus_creates_handle(void) {
    esp_err_t ret = init_i2c_bus(&bus);
    TEST_ASSERT_EQUAL_MESSAGE(ESP_OK, ret, "init_i2c_bus failed");
    TEST_ASSERT_NOT_NULL_MESSAGE(bus, "bus handle is NULL");
}

// does aht driver give us a valid handle
void test_aht_init_returns_handle(void) {
    ahtxx_config_t aht_cfg = {
        .i2c_address = I2C_AHTXX_DEV_ADDR,
        .i2c_clock_speed = I2C_AHTXX_DEV_CLK_SPD,
        .sensor_type = AHTXX_AHT10
    };
    esp_err_t ret = ahtxx_init(bus, &aht_cfg, &aht);
    TEST_ASSERT_EQUAL_MESSAGE(ESP_OK, ret, "ahtxx_init failed");
    TEST_ASSERT_NOT_NULL_MESSAGE(aht, "aht handle is NULL");
}

// does ens driver give us a valid handle
void test_ens_init_returns_handle(void) {
    ens160_config_t ens_cfg = I2C_ENS160_CONFIG_DEFAULT;
    esp_err_t ret = ens160_init(bus, &ens_cfg, &ens);
    TEST_ASSERT_EQUAL_MESSAGE(ESP_OK, ret, "ens160_init failed");
    TEST_ASSERT_NOT_NULL_MESSAGE(ens, "ens handle is NULL");
}

// does ens go into standard operating mode (0x02)
void test_ens_set_standard_mode_succeeds(void) {
    esp_err_t ret = ens160_enable_standard_mode(ens);
    TEST_ASSERT_EQUAL_MESSAGE(ESP_OK, ret, "ens160_enable_standard_mode failed");
}

// read just the aht sensor alone, no ens involved
void test_aht_read_temp_alone(void) {
    float temp, hum;
    esp_err_t ret = ahtxx_get_measurement(aht, &temp, &hum);
    TEST_ASSERT_EQUAL_MESSAGE(ESP_OK, ret, "aht reading failed alone");
    TEST_ASSERT_TRUE_MESSAGE(temp > -40.0f && temp < 85.0f, 
                            "aht temp out of datasheet range");
}

// read ens without setting compensation first, it must still work although less acurate
void test_ens_read_without_compensation(void) {
    ens160_air_quality_data_t aqd;
    esp_err_t ret = ens160_get_measurement(ens, &aqd);
    TEST_ASSERT_EQUAL_MESSAGE(ESP_OK, ret, "ens read failed without compensation");
    TEST_ASSERT_TRUE_MESSAGE(aqd.uba_aqi >= 0 && aqd.uba_aqi <= 5,
                             "aqi out of range even without comp");
}


// 2. Integration tests

// probe the bus for aht21 at 0x38
// this helped find aht is connected issues is with driver on CRC read
void test_bus_scan_finds_aht21(void) {
    esp_err_t ret = i2c_master_probe(bus, 0x38, 50);
    TEST_ASSERT_EQUAL_MESSAGE(ESP_OK, ret, "aht21 not found at 0x38");
}

// probe the bus for ens160 at 0x53
void test_bus_scan_finds_ens160(void) {
    esp_err_t ret = i2c_master_probe(bus, 0x53, 50);
    TEST_ASSERT_EQUAL_MESSAGE(ESP_OK, ret, "ens160 not found at 0x53");
}

// initialise both sensors together using iur custom function
void test_sensors_init_combined_success(void) {
    ahtxx_handle_t aht2;
    ens160_handle_t ens2;

    esp_err_t ret = init_i2c_sensors(bus, &aht2, &ens2);
    TEST_ASSERT_EQUAL_MESSAGE(ESP_OK, ret, "combined sensor initialisation failed");
}

// test the full pipeline: aht reads temp/hum -> feeds into ens -> ens gives aqi
void test_compensation_pipeline_works(void) {
    float temp, hum;
    ens160_air_quality_data_t aqd;

    esp_err_t ret = read_room_data(aht, ens, &aqd, &temp, &hum);
    TEST_ASSERT_EQUAL_MESSAGE(ESP_OK, ret, "full pipeline failed");
    TEST_ASSERT_TRUE_MESSAGE(temp > -40.0f, "temp too low");
    TEST_ASSERT_TRUE_MESSAGE(hum > 0.0f, "hum too low");
}

// manually set comp to 25c & 50% and see if ens accepts it
void test_ens_accepts_manual_compensation(void) {
    esp_err_t ret = ens160_set_compensation_factors(ens, 25.0f, 50.0f);
    TEST_ASSERT_EQUAL_MESSAGE(ESP_OK, ret, "setting manual comp failed");

    // ens needs a cycle to pick up new comp values
    vTaskDelay(pdMS_TO_TICKS(2000));

    ens160_air_quality_data_t aqd;
    ret = ens160_get_measurement(ens, &aqd);
    TEST_ASSERT_EQUAL_MESSAGE(ESP_OK, ret, "read after manual comp failed");
}


// 3. System testing i.e end to end

// ens160 needs a few reads to warm up as mentioned in datasheet
// datasheet says atleast 3 minutes for reasanable airquality readings
// a delay is added before start of this testing below for 180s i.e 3 minutes 

// first 3 are garbage, discard them and check if the 4th is valid
void test_ens160_warmup_readings_stabilize(void) {
    float temp, hum;
    ens160_air_quality_data_t aqd;

    for (int i = 0; i < 3; i++) {
        read_room_data(aht, ens, &aqd, &temp, &hum);
        vTaskDelay(pdMS_TO_TICKS(1000));
    }

    esp_err_t ret = read_room_data(aht, ens, &aqd, &temp, &hum);
    TEST_ASSERT_EQUAL(ESP_OK, ret);
    TEST_ASSERT_TRUE_MESSAGE(aqd.uba_aqi >= 0 && aqd.uba_aqi <= 5,
                        "aqi not valid after warmup");
}

// range test for aht21 datasheet says -40 to 85c
void test_temperature_in_plausible_range(void) {
    float temp, hum;
    ens160_air_quality_data_t aqd;

    esp_err_t ret = read_room_data(aht, ens, &aqd, &temp, &hum);
    TEST_ASSERT_EQUAL(ESP_OK, ret);
    TEST_ASSERT_TRUE_MESSAGE(temp > -40.0f && temp < 85.0f,
                        "temp outside aht21 spec range");
}

// range test for 0 to 100% relative humidity
void test_humidity_in_plausible_range(void) {
    float temp, hum;
    ens160_air_quality_data_t aqd;

    esp_err_t ret = read_room_data(aht, ens, &aqd, &temp, &hum);
    TEST_ASSERT_EQUAL(ESP_OK, ret);
    TEST_ASSERT_TRUE_MESSAGE(hum >= 0.0f && hum <= 100.0f,
                        "humidity out of 0-100% range");
}

// range test fr ens160 datasheet says aqi is always 1-5
void test_aqi_in_valid_range(void) {
    float temp, hum;
    ens160_air_quality_data_t aqd;

    esp_err_t ret = read_room_data(aht, ens, &aqd, &temp, &hum);
    TEST_ASSERT_EQUAL(ESP_OK, ret);
    TEST_ASSERT_TRUE_MESSAGE(aqd.uba_aqi >= 1 && aqd.uba_aqi <= 5,
                            "aqi must be 1-5 per datasheet");
}

// co2 in outdoor air is rougjly 400ppm so indoor should be atleast that
void test_eco2_above_atmospheric_baseline(void) {
    float temp, hum;
    ens160_air_quality_data_t aqd;

    esp_err_t ret = read_room_data(aht, ens, &aqd, &temp, &hum);
    TEST_ASSERT_EQUAL(ESP_OK, ret);
    TEST_ASSERT_TRUE_MESSAGE(aqd.eco2 >= 400,
                        "eco2 below 400ppm outside baseline");
}

// test for tvoc value negative
void test_tvoc_non_negative(void) {
    float temp, hum;
    ens160_air_quality_data_t aqd;

    esp_err_t ret = read_room_data(aht, ens, &aqd, &temp, &hum);
    TEST_ASSERT_EQUAL(ESP_OK, ret);
    TEST_ASSERT_TRUE_MESSAGE(aqd.tvoc >= 0, "tvoc si never negative");
}

// read twice with 2s gap, values shouldn't jump like crazy
void test_read_is_repeatable(void) {
    float temp1, temp2, hum1, hum2;
    ens160_air_quality_data_t aqd1, aqd2;

    esp_err_t ret1 = read_room_data(aht, ens, &aqd1, &temp1, &hum1);
    vTaskDelay(pdMS_TO_TICKS(2000));
    esp_err_t ret2 = read_room_data(aht, ens, &aqd2, &temp2, &hum2);

    TEST_ASSERT_EQUAL(ESP_OK, ret1);
    TEST_ASSERT_EQUAL(ESP_OK, ret2);

    // temp shouldn't jump more than 2c in 2 seconds
    float temp_delta = temp1 - temp2;
    if (temp_delta < 0) temp_delta = -temp_delta;
    TEST_ASSERT_FLOAT_WITHIN_MESSAGE(2.0f, 0.0f, temp_delta,
                                    "temp jumped >2c between reads");

    // humidity shouldn't jump more than 10% in 2 seconds
    float hum_delta = hum1 - hum2;
    if (hum_delta < 0) hum_delta = -hum_delta;
    TEST_ASSERT_FLOAT_WITHIN_MESSAGE(10.0f, 0.0f, hum_delta,
                                      "humidity jumped >10% between reads");
}

// read too fast on purpose, then wait and try again
// system should recover
void test_retry_after_failed_read(void) {
    float temp, hum;
    ens160_air_quality_data_t aqd;

    esp_err_t ret = read_room_data(aht, ens, &aqd, &temp, &hum);
    TEST_ASSERT_EQUAL_MESSAGE(ESP_OK, ret, "first read should work");

    // read again too fast (only 100ms), might fail, thats ok
    vTaskDelay(pdMS_TO_TICKS(100));
    read_room_data(aht, ens, &aqd, &temp, &hum);

    // wait proper interval, should recover
    vTaskDelay(pdMS_TO_TICKS(2000));
    ret = read_room_data(aht, ens, &aqd, &temp, &hum);
    TEST_ASSERT_EQUAL_MESSAGE(ESP_OK, ret, "should recover after proper delay");
}


// 4.Perfirmance testing for stability
// the whole read pipeline should finish under 100ms
// we dont need it just for sake of testing
void test_i2c_read_latency_under_100ms(void) {
    float temp, hum;
    ens160_air_quality_data_t aqd;

    int64_t start = esp_timer_get_time();
    esp_err_t ret = read_room_data(aht, ens, &aqd, &temp, &hum);
    int64_t elapsed = esp_timer_get_time() - start;

    TEST_ASSERT_EQUAL(ESP_OK, ret);
    TEST_ASSERT_TRUE_MESSAGE(elapsed < 100000, "read took > 100ms");
    ESP_LOGI(TAG, "read latency: %lld us", elapsed);
}

// 10 consecutive reads at 2s interval, none should fail
void test_sustained_polling_at_2s(void) {
    float temp, hum;
    ens160_air_quality_data_t aqd;
    int failures = 0;

    for (int i = 0; i < 10; i++) {
        esp_err_t ret = read_room_data(aht, ens, &aqd, &temp, &hum);
        if (ret != ESP_OK) failures++;
        vTaskDelay(pdMS_TO_TICKS(2000));
    }

    TEST_ASSERT_EQUAL_MESSAGE(0, failures, "some reads failed during sustained polling");
}

// find the fastest interval where readings stay stable (500ms, 1s, 1.5s, 2s)
// 500ms is pretty stable from testing
void test_minimum_stable_polling_interval(void) {
    float prev_temp, temp, prev_hum, hum;
    ens160_air_quality_data_t aqd;

    read_room_data(aht, ens, &aqd, &prev_temp, &prev_hum);

    for (int interval_ms = 500; interval_ms <= 2000; interval_ms += 500) {
        bool stable = true;
        for (int i = 0; i < 5; i++) {
            vTaskDelay(pdMS_TO_TICKS(interval_ms));
            esp_err_t ret = read_room_data(aht, ens, &aqd, &temp, &hum);
            if (ret != ESP_OK) {
                stable = false;
                break;
            }
            float delta = temp - prev_temp;
            if (delta < 0) delta = -delta;
            if (delta > 5.0f) {
                stable = false;
                break;
            }
            prev_temp = temp;
            prev_hum = hum;
        }
        if (stable) {
            ESP_LOGI(TAG, "min stable interval: %d ms", interval_ms);
            TEST_ASSERT_TRUE(true);
            return;
        }
    }
    TEST_FAIL_MESSAGE("no stable polling interval found between 500-2000ms");
}

// how long does it take to probe both sensors on the i2c bus
void test_i2c_bus_probe_speed(void) {
    int64_t start = esp_timer_get_time();
    i2c_master_probe(bus, 0x38, 50);
    i2c_master_probe(bus, 0x53, 50);
    int64_t elapsed = esp_timer_get_time() - start;

    TEST_ASSERT_TRUE_MESSAGE(elapsed < 200000, "bus probe took > 200ms");
    ESP_LOGI(TAG, "probe time for both sensors: %lld us", elapsed);
}


// 5.User acceptance test -  long running (not really fully doing tho)

// 30 reads at 2s = 60 seconds straight, should have zero failures
void test_continuous_run_60_seconds(void) {
    float temp, hum;
    ens160_air_quality_data_t aqd;
    int failures = 0;

    for (int i = 0; i < 30; i++) {
        esp_err_t ret = read_room_data(aht, ens, &aqd, &temp, &hum);
        if (ret != ESP_OK) failures++;
        vTaskDelay(pdMS_TO_TICKS(2000));
    }

    TEST_ASSERT_TRUE_MESSAGE(failures == 0, "reads failed in 60s continuous run");
}

// read 50 times, check heap before and after
// if heap shrinks a lot something is leaking
// need this since we are running C - THE GODS LANGUAGE
void test_no_memory_leak_over_50_reads(void) {
    float temp, hum;
    ens160_air_quality_data_t aqd;
    int free_start = heap_caps_get_free_size(MALLOC_CAP_DEFAULT);

    for (int i = 0; i < 50; i++) {
        read_room_data(aht, ens, &aqd, &temp, &hum);
        vTaskDelay(pdMS_TO_TICKS(500));
    }

    int free_end = heap_caps_get_free_size(MALLOC_CAP_DEFAULT);
    int leaked = free_start - free_end;

    ESP_LOGI(TAG, "heap: start=%d end=%d leaked=%d bytes", free_start, free_end, leaked);
    // allow 512 bytes tolerance, small fluctuations are normal
    TEST_ASSERT_INT_WITHIN_MESSAGE(512, 0, leaked, "memory leak found over 50 reads");
}

// fresh init from scratch, how long till first valid reading
// ens160 warmup takes a few seconds so we expect under 15s
void test_initial_read_after_cold_boot(void) {
    ahtxx_handle_t aht3;
    ens160_handle_t ens3;

    esp_err_t ret = init_i2c_sensors(bus, &aht3, &ens3);
    TEST_ASSERT_EQUAL(ESP_OK, ret);

    float temp, hum;
    ens160_air_quality_data_t aqd;

    int64_t start = esp_timer_get_time();

    // discard first 3 reads, they are garbage while ens warms  for 3 minutes
    // ens warmed up already so no need for 3 minute wait again
    for (int i = 0; i < 3; i++) {
        read_room_data(aht3, ens3, &aqd, &temp, &hum);
        vTaskDelay(pdMS_TO_TICKS(1000));
    }

    ret = read_room_data(aht3, ens3, &aqd, &temp, &hum);
    int64_t elapsed_ms = (esp_timer_get_time() - start) / 1000;

    TEST_ASSERT_EQUAL(ESP_OK, ret);
    TEST_ASSERT_TRUE_MESSAGE(elapsed_ms < 15000, "first valid read took > 15s");
    ESP_LOGI(TAG, "cold boot to first valid read: %lld ms", elapsed_ms);
}

// make sure no field is nan or empty after a read
// very important since we do not full bound checks for value in code
// purely testing so we catch error
void test_all_sensor_fields_populated(void) {
    float temp, hum;
    ens160_air_quality_data_t aqd;

    esp_err_t ret = read_room_data(aht, ens, &aqd, &temp, &hum);
    TEST_ASSERT_EQUAL(ESP_OK, ret);

    ESP_LOGI(TAG, "  Temp: %.2f C", temp);
    ESP_LOGI(TAG, "  Hum:  %.2f %%", hum);
    ESP_LOGI(TAG, "  AQI:  %u", aqd.uba_aqi);
    ESP_LOGI(TAG, "  TVOC: %u ppb", aqd.tvoc);
    ESP_LOGI(TAG, "  eCO2: %u ppm", aqd.eco2);
    ESP_LOGI(TAG, "  ETOH: %u ppb", aqd.etoh);

    TEST_ASSERT_FALSE_MESSAGE(isnan(temp), "temperature is nan");
    TEST_ASSERT_FALSE_MESSAGE(isnan(hum), "humidity is nan");
}


/*
    app_main - runs everything in 5 stages
    phase 1 and 2 will run first for initialsing and seting hardware
    phase 3 needs a 30s wait for ens160 warmup
    phase 4 and 5 are kind of stress tests 
*/


void app_main(void) {

    // phase 1: unit tests to check  proper hardware initialzation
    ESP_LOGI(TAG, "--------------------------------------------");
    ESP_LOGI(TAG, " PHASE 1: unit tests (6)");
    ESP_LOGI(TAG, "--------------------------------------------");
    UNITY_BEGIN();
    RUN_TEST(test_init_i2c_bus_creates_handle);
    RUN_TEST(test_aht_init_returns_handle);
    RUN_TEST(test_ens_init_returns_handle);
    RUN_TEST(test_ens_set_standard_mode_succeeds);
    RUN_TEST(test_aht_read_temp_alone);
    RUN_TEST(test_ens_read_without_compensation);
    UNITY_END();

    // phase 2: integration - do things work together
    ESP_LOGI(TAG, "--------------------------------------------");
    ESP_LOGI(TAG, " PHASE 2: integration tests (5)");
    ESP_LOGI(TAG, "--------------------------------------------");
    UNITY_BEGIN();
    RUN_TEST(test_bus_scan_finds_aht21);
    RUN_TEST(test_bus_scan_finds_ens160);
    RUN_TEST(test_sensors_init_combined_success);
    RUN_TEST(test_compensation_pipeline_works);
    RUN_TEST(test_ens_accepts_manual_compensation);
    UNITY_END();

    // ens160 needs time to stabilize, wait 180s before system tests
    ESP_LOGI(TAG, "waiting for ens160 warmup (180s)...");
    vTaskDelay(pdMS_TO_TICKS(180000));

    // phase 3: system tests - end to end correctness
    ESP_LOGI(TAG, "--------------------------------------------");
    ESP_LOGI(TAG, " PHASE 3: system tests (8)");
    ESP_LOGI(TAG, "--------------------------------------------");
    UNITY_BEGIN();
    RUN_TEST(test_ens160_warmup_readings_stabilize);
    RUN_TEST(test_temperature_in_plausible_range);
    RUN_TEST(test_humidity_in_plausible_range);
    RUN_TEST(test_aqi_in_valid_range);
    RUN_TEST(test_eco2_above_atmospheric_baseline);
    RUN_TEST(test_tvoc_non_negative);
    RUN_TEST(test_read_is_repeatable);
    RUN_TEST(test_retry_after_failed_read);
    UNITY_END();

    // phase 4: performance testing
    ESP_LOGI(TAG, "--------------------------------------------");
    ESP_LOGI(TAG, " PHASE 4: performance tests (4)");
    ESP_LOGI(TAG, "--------------------------------------------");
    UNITY_BEGIN();
    RUN_TEST(test_i2c_read_latency_under_100ms);
    RUN_TEST(test_sustained_polling_at_2s);
    RUN_TEST(test_minimum_stable_polling_interval);
    RUN_TEST(test_i2c_bus_probe_speed);
    UNITY_END();

    // phase 5: user acceptance tsting
    ESP_LOGI(TAG, "--------------------------------------------");
    ESP_LOGI(TAG, " PHASE 5: user acceptance tests (4)");
    ESP_LOGI(TAG, "--------------------------------------------");
    UNITY_BEGIN();
    RUN_TEST(test_continuous_run_60_seconds);
    RUN_TEST(test_no_memory_leak_over_50_reads);
    RUN_TEST(test_initial_read_after_cold_boot);
    RUN_TEST(test_all_sensor_fields_populated);
    UNITY_END();

    ESP_LOGI(TAG, "--------------------------------------------");
    ESP_LOGI(TAG, " all 27 tests done in 5 phases");
    ESP_LOGI(TAG, "--------------------------------------------");

    // halt here, tests are finished
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}