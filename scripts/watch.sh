#!/bin/bash
set -eo pipefail
cd "$(dirname "$0")"
if [[ ! -f CMakePresets.json ]]; then cd ..; fi
case "${1:-}" in
    flash|monitor) ;;
    *) echo "Usage: ./watch.sh flash|monitor [/dev/cu.usbmodem1101]" >&2; exit 2 ;;
esac
export ESPPORT=${2:-/dev/cu.usbmodem1101}
if [[ ! -c "$ESPPORT" || "$ESPPORT" != /dev/cu.usbmodem* ]]; then
    echo "Check the watch connection and port with ls /dev/cu.*" >&2
    exit 1
fi
export IDF_PATH="$HOME/GIT/esp-idf"
source "$IDF_PATH/export.sh" >/dev/null
if [[ "$1" == flash ]]; then
    export ESPBAUD=460800
    cmake --build --preset esp32s3 --target flash
fi
exec python -m esp_idf_monitor --no-reset --target esp32s3 --toolchain-prefix xtensa-esp32s3-elf- -p "$ESPPORT" -b 115200 build/esp32s3/rest_logger.elf
