## I am making this project to
1. learn and improve in ESP-IDF v6.0
2. do unit testing on esp32 with unity (test driven development)
3. monitor my room's co2, temp and humidity
4. learn and use some kind of ml (tinyml / tf-lite) on esp32 for processing sensor data
5. plug that into my homeserver dashboard with influxdb and grafana

## To simplify development I am doing it in 4 phases

1. Get ENS160+AHT21 working with ESP-IDF and see output in serial monitor
2. Train an ml model and get it running on the esp32
3. Deploy influxdb and grafana on homeserver, push data from esp32
4. Maybe add some display for a cute desk setup

## Hardware

- [MUSELABS NanoESP32-C6](https://www.tindie.com/products/johnnywu/nanoesp32-c6-development-board/) (16MB flash, BOYA chip)
- ENS160 air quality sensor (eCO2, TVOC, AQI) on i2c at 0x53
- AHT21 temp/humidity sensor on i2c at 0x38

## Wiring

| ENS160/AHT21 | ESP32-C6 |
|---|---|
| SDA | GPIO 18 |
| SCL | GPIO 19 |
| VCC | 3.3V |
| GND | GND |

Both sensors share the same i2c bus.

## Quick start

You need ESP-IDF v5.5+ installed. Then:

```bash
cp sdkconfig.defaults.example sdkconfig.defaults
# edit sdkconfig.defaults with your wifi and influxdb creds
idf.py set-target esp32c6
idf.py build
idf.py flash monitor
```

## Configuration

Copy `sdkconfig.defaults.example` to `sdkconfig.defaults` and fill in:

- `CONFIG_WIFI_SSID` - your wifi name
- `CONFIG_WIFI_PASSWORD` - your wifi password
- `CONFIG_INFLUX_URL` - your influxdb url (e.g. http://192.168.1.100:8086)
- `CONFIG_INFLUX_TOKEN` - your influxdb api token
- `CONFIG_INFLUX_ORG` - your influxdb org
- `CONFIG_INFLUX_BUCKET` - your influxdb bucket name
- `CONFIG_INFLUX_INTERVAL_MS` - push interval in ms (default 10000)

`sdkconfig.defaults` is gitignored so your creds don't end up on github.

## Project structure

```
main/
  main.c           - entry point, reads sensors, classifies, pushes to influxdb
  sensors.c/h      - i2c bus init, sensor init, read_room_data()
  air_quality_ml.c/h - RandomForest classifier exported from sklearn via m2cgen
  wifi.c/h          - wifi station + NTP time sync, blocks until connected
  influx.c/h        - push data to influxdb v2 over HTTP
test/
  test_sensors.c    - 27 tests across 5 phases (unit/integration/system/perf/acceptance)
model_ml/
  synthetic_data/   - data generation + model training scripts
  mixed_data/        - WIP: mixed real + public dataset training
```

## ML model

The classifier is a RandomForest (5 trees, depth 3) trained on synthetic data. It takes 5 inputs (temp, humidity, tvoc, eco2, aqi) and outputs one of 3 classes:

| Class | Label | Meaning |
|---|---|---|
| 0 | CLEAN | Good air quality |
| 1 | MODERATE | Getting stuffy |
| 2 | POOR | Ventilate now |

The model is exported to pure C using [m2cgen](https://github.com/BayesWitnesses/m2cgen) so there is no tf-lite runtime or any library dependency on the esp32 side. It is just if-else trees in C.

The training pipeline is in `model_ml/synthetic_data/`. Right now it runs on synthetic data because I don't have enough real room data yet. The `mixed_data/` folder has a WIP script to train on a mix of real sensor data and public air quality datasets, but that is not done yet.

### Retrain the model

```bash
cd model_ml/synthetic_data
python3 -m venv ../.venv
source ../.venv/bin/activate
pip install -r ../requirements.txt
python data_generation.py   # generates synthetic_data.csv
python model_training.py    # trains model, writes synthetic_model.c
```

Then copy the C functions from `synthetic_model.c` into `main/air_quality_ml.c`.

## Running tests

27 tests split into 5 phases. Tests run on real hardware (not mocks).

```bash
idf.py set-target esp32c6
idf.py build -DBUILD_TEST=1
idf.py flash monitor
```

The test binary replaces `app_main` with a test runner that goes through all 5 phases. Phase 3 has a 3 minute wait because ENS160 needs warmup time.

Phases:
1. Unit tests (6) - i2c bus init, sensor handles
2. Integration tests (5) - bus scan, combined init, compensation pipeline
3. System tests (8) - warmup, range checks, repeatability, error recovery
4. Performance tests (4) - read latency, sustained polling, min stable interval, bus probe speed
5. Acceptance tests (4) - 60s continuous run, memory leak check, cold boot time, field validation

## Serial output

After flashing the main firmware, you should see something like this:

```
I (11219) MAIN: ╔══════════════════════════╗
I (11219) MAIN:   Temp     :  20.97 °C
I (11219) MAIN:   Humidity :  63.07 %RH
I (11229) MAIN:   AQI      :  1
I (11229) MAIN:   TVOC     :  24 ppb
I (11229) MAIN:   eCO2     :  400 ppm
I (11229) MAIN:   AI Stat  : [CLEAN]
I (11239) MAIN: ╚══════════════════════════╝
```

Data is pushed to influxdb every 10 seconds (configurable via `CONFIG_INFLUX_INTERVAL_MS`).

## Added notes

If i find things you should consider in setup or drivers or configs, I will write in phases.md. That file has the real development log with all the gotchas.

## License

This is a personal learning project. Do whatever you want with it.