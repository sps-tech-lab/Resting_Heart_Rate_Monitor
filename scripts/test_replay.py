"""Exercise the replay command without requiring personal recordings."""
import json
import subprocess
import sys
import tempfile
from pathlib import Path

with tempfile.TemporaryDirectory(prefix="IMU replay ") as tmp:
    folder = Path(tmp)
    command = [sys.argv[1], folder]
    calibration = {"axes": ["x", "y", "z"], "applied": False,
                   "bias_counts": [5000, 2000, 4000], "counts_per_g": [1000, 2000, 3000]}
    (folder / "metadata.json").write_text(json.dumps({"imu": {"calibration": calibration}}))
    (folder / "summary.json").write_text(json.dumps(
        {"duration_us": 4800000, "imu": 300, "complete": False}))
    (folder / "events.csv").write_text(
        "t_us,event,value\n3100000,wrist_check,1\n3200000,wrist_check,2\n")
    with (folder / "imu.csv").open("w") as stream:
        stream.write("seq,t_us,ax_raw,ay_raw,az_raw,flags\n")
        for i in range(300):
            raw = "5000,2000,7000" if i < 140 else "5590,2260,1612"
            stream.write(f"{i},{16000*i},{raw},0\n")
    output = subprocess.check_output(command, text=True)
    for expected in ("incomplete recording", "Raises 1 | matched 1/2", "unmarked 0",
                     "Recall 50.0%", "Missed markers: [2]"):
        if expected not in output:
            raise RuntimeError(output)
    calibration["counts_per_g"][0] = 0
    (folder / "metadata.json").write_text(json.dumps({"imu": {"calibration": calibration}}))
    result = subprocess.run(command, capture_output=True, text=True)
    if result.returncode != 1 or "Invalid calibration" not in result.stderr:
        raise RuntimeError("Invalid calibration was not rejected")
