import json
import subprocess
import sys
import tempfile
from pathlib import Path

verify = Path(__file__).with_name("verify_v02.py")
with tempfile.TemporaryDirectory() as tmp:
    for _ in range(2):
        subprocess.run([sys.argv[1], tmp], check=True)
    for index in (1, 2):
        session = Path(tmp) / f"session_test_{index}"
        metadata = json.loads((session / "metadata.json").read_text())
        if metadata["imu"]["calibration"] is not None:
            raise RuntimeError("Synthetic fixture inherited board calibration")
        subprocess.run([sys.executable, verify, session], check=True)
    with (session / "imu.csv").open("a") as out:
        out.write("0,0,0,0,8192,0\n")
    if subprocess.run([sys.executable, verify, session]).returncode == 0:
        raise RuntimeError("Duplicate sample accepted")

    subprocess.run([sys.argv[2], tmp], check=True)
    interrupted = Path(tmp) / "session_test_3"
    if subprocess.run([sys.executable, verify, interrupted]).returncode == 0:
        raise RuntimeError("Interrupted session accepted")
    if "imu_error" not in (interrupted / "events.csv").read_text():
        raise RuntimeError("Missing IMU failure event")
    calibration = json.loads((interrupted / "metadata.json").read_text())["imu"]["calibration"]
    if (calibration["bias_counts"] != [-1.5, 2, 3] or
            calibration["counts_per_g"] != [8100, 8200, 8300] or
            calibration["axes"] != ["x", "y", "z"] or calibration["applied"] is not False):
        raise RuntimeError("Invalid accelerometer calibration metadata")
    if (interrupted / "imu.csv").read_text().splitlines()[1] != "0,0,0,0,8192,0":
        raise RuntimeError("Calibration changed the raw IMU sample")
    events = (interrupted / "events.csv").read_text().splitlines()
    transitions = [row for row in events if ",state," in row]
    if transitions != ["0,state,ACTIVE", "64000,state,WRIST UP"]:
        raise RuntimeError("Incorrect state transitions")
    summary = json.loads((interrupted / "summary.json").read_text())
    if summary["imu_retries"] != 2 or summary["imu_failed_register"] != 0x35:
        raise RuntimeError("Missing retry diagnostics")
