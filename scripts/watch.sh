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
build_dir=build/watch
if [[ "$1" == flash ]]; then
    export ESPBAUD=460800
    # Configure explicitly so Ninja never loops on CMake regeneration.
    # Keep this cache separate from CLion's build/esp32s3.
    export IDF_COMPONENT_MANAGER=0
    cmake --preset esp32s3 -B "$build_dir" -DCMAKE_SUPPRESS_REGENERATION=ON
    cmake --build "$build_dir" --target flash
elif [[ ! -f "$build_dir/rest_logger.elf" ]]; then
    build_dir=build/esp32s3
fi
exec python -m esp_idf_monitor --no-reset --target esp32s3 --toolchain-prefix xtensa-esp32s3-elf- -p "$ESPPORT" -b 115200 "$build_dir/rest_logger.elf"
