## Phase 1
- added drivers from ESP component registry to (main/idf_component.yml)
- issue with adding esp_utils if we add original dependency esp-idf throws error that there a 2 esp_utils i.e driver itself downloads a variant. This can be fixed using "/" which tells both are same
- issue with my ahtxx driver, which expects CRC when used config for AHT21, so i used my config which tells driver it is AHT10 then it reads 6 bytes instead of 7
- customised sdkconfig since my esp32c6 is one from [MUSELABS](https://www.tindie.com/products/johnnywu/nanoesp32-c6-development-board/) which has 16MB flash and uses **BOYA** chip
- finally working output from via serial console as below
```bash
I (11219) WORKING: ╔══════════════════════════╗
I (11219) WORKING:   Temp : 20.97 °C
I (11219) WORKING:   Humidity : 63.07 %RH
I (11229) WORKING:   AQI : 1 
I (11229) WORKING:   TVOC : 24 ppb
I (11229) WORKING:   eCO2 : 400 ppm
I (11239) WORKING: ╚══════════════════════════╝
``` 

## Phase 2

- decided to use sklearn RandomForest exported to C via m2cgen instead of tinyml/tflite
- reason: no runtime dependency, just if-else trees compiled into the firmware, way simpler
- model takes 5 inputs: temperature, humidity, tvoc, eco2, aqi
- outputs 3 classes: 0=CLEAN, 1=MODERATE, 2=POOR

### data generation
- only had real clean-room data from my esp32 (the csv from serial capture in `main.c` commented out section)
- generated synthetic moderate and poor data around plausible distributions
- `data_generation.py` reads `esp_raw_log.csv` (label=0 clean), generates moderate (label=1) and poor (label=2) rows
- mixed and shuffled into `synthetic_data.csv`

### model training
- `model_training.py` trains a RandomForest with 5 estimators, max depth 3
- got decent accuracy on synthetic data but that doesn't mean much since the data is synthetic
- exports to C via m2cgen, writes `synthetic_model.c`
- i copied the relevant functions into `main/air_quality_ml.c`, added a thin wrapper `classify_air_quality()` that takes the sensor values and returns the class index

### gotchas
- m2cgen exports the full model including training-time variable names like `var0`, `var5` etc. the code works but is not readable. don't try to hand-edit it, just retrain and re-export.
- the model is trained on synthetic data so it is probably overfit to made-up distributions. need real data from different conditions to make it reliable. the `mixed_data/` folder has a WIP script to train on a mix of real sensor data + public air quality datasets (figshare, UCI AirQuality) but that is not done yet.
- `score()` function in the generated code uses double arrays. on esp32c6 (32-bit RISC-V) doubles are emulated in software so it is a bit slower than float would be, but for a 5-tree depth-3 forest running once every 10 seconds it doesn't matter at all.

### serial output now includes classification
```bash
I (11239) MAIN:   AI Stat  : [CLEAN]
```

## Phase 3

- wifi.c: station mode, connects to SSID from sdkconfig, retries up to 10 times, 30s timeout. also does NTP sync via pool.ntp.org because influxdb wants timestamps.
- influx.c: on init, does a health check GET to `/health`. on each push, POSTs a line protocol string to `/api/v2/write` with org, bucket, and ms precision.
- data format sent to influxdb:
  ```
  room_sensors ens_aqi=1,ml_class=0,temp=20.97,hum=63.07,tvoc=24,eco2=400 <timestamp_ms>
  ```
- push interval is configurable via `CONFIG_INFLUX_INTERVAL_MS` (default 10 seconds)
- influxdb and grafana are not deployed on my homeserver yet. the esp32 code is ready and will push as soon as there is an endpoint to receive it.
- grafana dashboard: pending, need to deploy influxdb first

### gotchas
- sdkconfig.defaults has real credentials in it and is gitignored. always copy from `sdkconfig.defaults.example` and fill in your own values.
- NTP sync has a 10s timeout. if it fails, the program continues but timestamps will be wrong (epoch 0). check logs for "time sync timed out" warning.

## Phase 4

- not started yet
- plan: add a small OLED or e-ink display to the desk setup
- show current temp, humidity, AQI, and the ML classification label
- maybe add a blinking LED or something for poor air quality alert
- whatever feels cute on a desk

## Test suite (runs across all phases)

- 27 tests in 5 phases, runs on real hardware
- see readme.md for the full breakdown
- build with `idf.py build -DBUILD_TEST=1` and flash
- phase 3 tests have a 3 minute delay for ENS160 warmup, just wait