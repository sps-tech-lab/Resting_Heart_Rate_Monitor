# Resting Heart Rate Monitor

Board: Waveshare ESP32-S3-Touch-AMOLED-2.06

ESP-IDF version: v5.5.5

## Setup

Install CMake 3.21+, Ninja and Python 3. For the board build, install ESP-IDF
with ESP32-S3 tools. Run once after cloning, before opening CLion:

```bash
./scripts/setup-clion.sh
```

This generates the local `esp32s3` preset. The default SDK is `~/GIT/esp-idf`.
For another SDK location pass its path to the setup script. The host build
doesn't require ESP-IDF or this setup step.

## Build

```bash
# board
cmake --preset esp32s3
cmake --build --preset esp32s3

# host
cmake --preset host
cmake --build --preset host
ctest --preset host
```

## Flash and monitor

* Set `esp32s3` preset
* Connect the watch with the microSD card inserted
* Run:
```bash
ls /dev/cu.*
./scripts/watch.sh flash
```

To attach during an existing run
```bash
./scripts/watch.sh monitor
```

## Dataset session list


* Press BOOT to start recording
* 2min - Sitting, arm relaxed
* 2min - Deliberate wrist raises
* 2min - Typing and mouse usage
* 2min - Walking
* 2min - Wrist raises while walking
* 2min - Repetitive hand movements
* 2min - Resting in bed
* Hold BOOT to finish session


## Set wirst-up marker

```
BOOT button short press
```

## Replay session on the host

```bash
./build/host/session_replay /path/to/session_imu_XX
```
