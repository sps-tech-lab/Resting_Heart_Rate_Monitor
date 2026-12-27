# Waveshare ESP32-S3-Touch-AMOLED-2.06

Select this board with PRJ_BOARD=waveshare.esp32-s3-touch-amoled-2.06.
The board package owns ESP-IDF driver dependencies, pins, clock, SD mount,
USB console and memory defaults. See [schematic](hw/docs/Waveshare_ESP32-S3-Touch-AMOLED-2.06_Schematic.pdf).

The watch has 32 MiB DIO flash and 8 MiB octal PSRAM. SDMMC uses CLK 2,
CMD 1 and D0 3. Leave GPIO17 unused. J4 shares VCC3V3 with the MCU.
No separate card power enable is needed. Mount failures never trigger formatting.

Use a fresh build directory when changing boards or SDK defaults because
the generated sdkconfig persists in the build directory.

## v0.2

The acquisition task owns I²C (SDA 15, SCL 14). It checks QMI8658 ID 0x05
at 0x6B or 0x6A, polls accelerometer data-ready and reads six raw bytes.
AXP2101 at 0x34 is read every five seconds. The main task drains a 512-entry
queue to SD. A separate task refreshes the CO5300 from a single-slot status
mailbox. The display uses QSPI data 4–7, CLK 11, CS 12, reset 8 and a
22-column offset. No touch, LVGL or external SDK components are required.

The register and panel settings follow the [Waveshare examples](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-2.06/tree/b69801e9f059a4ee1a7b7871e56bd6b99ebfe4fe/examples).
The bundled glyphs are generated from DejaVu Sans Bold. See bsp/FONT-LICENSE.txt.
Regenerate with Pillow using scripts/make_font.py and a path to DejaVuSans-Bold.ttf,
redirecting stdout to bsp/font.inc.
