#!/bin/bash
set -e
cd "$(dirname "$0")"
if [[ ! -f CMakePresets.json ]]; then cd ..; fi
export IDF_PATH="${1:-$HOME/GIT/esp-idf}"
source "$IDF_PATH/export.sh"
python scripts/generate_presets.py
