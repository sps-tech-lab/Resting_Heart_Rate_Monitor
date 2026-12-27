# Waveshare ESP32-S3-Touch-AMOLED-2.06

Select this board with PRJ_BOARD=waveshare.esp32-s3-touch-amoled-2.06.
The board package owns ESP-IDF driver dependencies, pins, clock, SD mount,
USB console and memory defaults. See [schematic](hw/docs/Waveshare_ESP32-S3-Touch-AMOLED-2.06_Schematic.pdf).

The watch has 32 MiB DIO flash and 8 MiB octal PSRAM. SDMMC uses CLK 2,
CMD 1 and D0 3. Leave GPIO17 unused. J4 shares VCC3V3 with the MCU.
No separate card power enable is needed. Mount failures never trigger formatting.

Use a fresh build directory when changing boards or SDK defaults because
the generated sdkconfig persists in the build directory.
