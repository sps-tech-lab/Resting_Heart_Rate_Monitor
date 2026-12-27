#!/bin/bash
set -eo pipefail
umask 077
port=${1:-}
if [[ -z "$port" ]]; then
    shopt -s nullglob
    ports=(/dev/cu.usbmodem* /dev/cu.usbserial* /dev/cu.SLAB_USBtoUART*)
    if (( ${#ports[@]} != 1 )); then
        echo "Connect the watch and pass its port as argument, e.g. /dev/cu.usbmodem101" >&2
        exit 1
    fi
    port=${ports[0]}
fi
[[ -c "$port" ]] || { echo "Missing serial port: $port" >&2; exit 1; }
export IDF_PATH="$HOME/GIT/esp-idf"
source "$IDF_PATH/export.sh"
mkdir -p "$HOME/ESP-backups"
dir=$(mktemp -d "$HOME/ESP-backups/watch-$(date +%Y%m%d-%H%M%S)-XXXXXX")
echo "Port $port, output $dir"
cd "$dir"
tool=(esptool.py --chip esp32s3 --port "$port" --baud 460800)
"${tool[@]}" --after no_reset read_flash 0 ALL factory.partial | tee read.log
test -s factory.partial
"${tool[@]}" --before no_reset verify_flash 0 factory.partial | tee verify.log
mv factory.partial factory.bin
shasum -a 256 factory.bin | tee SHA256SUMS
echo "Verified backup: $dir/factory.bin"
