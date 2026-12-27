"""Generate the local ESP32-S3 preset after sourcing ESP-IDF's export.sh."""

import json
import os
import sys
from pathlib import Path

PRESETS = Path("CMakeUserPresets.json")
BOARD = "esp32s3"


def sdk_environment():
    keys = ("IDF_PATH", "IDF_TOOLS_PATH", "IDF_PYTHON_ENV_PATH",
            "ESP_ROM_ELF_DIR", "OPENOCD_SCRIPTS")
    env = {key: os.environ[key] for key in keys if key in os.environ}
    tools = env.get("IDF_TOOLS_PATH", str(Path.home() / ".espressif"))
    roots = (env["IDF_PATH"] + "/", tools + "/")
    paths = [p for p in os.environ["PATH"].split(":") if p.startswith(roots)]
    paths.extend(["/opt/local/bin", "/opt/homebrew/bin", "$penv{PATH}"])
    env["PATH"] = ":".join(dict.fromkeys(paths))
    return env


def update(data, section, **settings):
    presets = data.setdefault(section, [])
    presets[:] = [p for p in presets if p["name"] != BOARD]
    presets.append({"name": BOARD, **settings})


def main():
    data = json.loads(PRESETS.read_text()) if PRESETS.exists() else {"version": 3}
    update(data, "configurePresets", inherits="idf-base",
           environment=sdk_environment(), cacheVariables={"PYTHON": sys.executable})
    update(data, "buildPresets", configurePreset=BOARD)
    PRESETS.write_text(json.dumps(data, indent=2) + "\n")


if __name__ == "__main__":
    main()
