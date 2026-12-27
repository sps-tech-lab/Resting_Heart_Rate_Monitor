import subprocess
import sys
import tempfile
from pathlib import Path

verify = Path(__file__).with_name("verify.py")
with tempfile.TemporaryDirectory() as tmp:
    for _ in range(2):
        subprocess.run([sys.argv[1], tmp], check=True)
    for index in (1, 2):
        session = Path(tmp) / f"session_test_{index}"
        subprocess.run([sys.executable, verify, session], check=True)
    with (session / "imu.csv").open("a") as out:
        out.write("0,0,0,0,16384,0,0,0,0\n")
    if subprocess.run([sys.executable, verify, session]).returncode == 0:
        raise RuntimeError("Duplicate sample accepted")
